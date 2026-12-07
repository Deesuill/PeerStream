#include "StreamManager.h"

#include "CameraManager.h"
#include "ImageCodec.h"

#include "../network/NetworkManager.h"
#include "../network/Protocol.h"

#include <QDateTime>
#include <QMetaType>
#include <QDebug>

StreamManager::StreamManager(CameraManager *camera, NetworkManager *network, QObject *parent) : QObject(parent),m_camera(camera),m_network(network)
{
    connect(m_camera, &CameraManager::frameCaptured, this, &StreamManager::onCapturedFrame);
    connect(m_camera, &CameraManager::activeChanged, this, &StreamManager::onCameraStateChanged);
    connect(m_network, &NetworkManager::videoFrameReceived, this, &StreamManager::onReceivedFrame);
    connect(m_network, &NetworkManager::remoteStreamStarted, this, &StreamManager::onRemoteStreamStarted);
    connect(m_network, &NetworkManager::remoteStreamStopped, this, &StreamManager::onRemoteStreamStopped);
    connect(m_network, &NetworkManager::stateChanged, this, &StreamManager::onNetworkStateChanged);

    m_statisticsTimer.setInterval(1000);
    connect(&m_statisticsTimer, &QTimer::timeout, this, &StreamManager::updateStatistics);

    m_statisticsClock.start();
    m_statisticsTimer.start();

    qRegisterMetaType<QVideoFrame>();

    m_processor = new FrameProcessor();

    m_processor->moveToThread(&m_processingThread);

    connect(&m_processingThread, &QThread::finished, m_processor, &QObject::deleteLater);
    connect(this, &StreamManager::processFrameRequested, m_processor, &FrameProcessor::processFrame, Qt::QueuedConnection);
    connect(m_processor, &FrameProcessor::frameProcessed, this, &StreamManager::onFrameProcessed, Qt::QueuedConnection);
    connect(m_processor, &FrameProcessor::processingFailed, this, &StreamManager::onProcessingFailed, Qt::QueuedConnection);

    m_processingThread.setObjectName("VideoProcessingThread");

    m_processingThread.start();
}

StreamManager::~StreamManager()
{
    m_processingThread.quit();

    m_processingThread.wait();
}

bool StreamManager::streaming() const
{
    return m_streaming;
}

bool StreamManager::receiving() const
{
    return m_receiving;
}

bool StreamManager::canStart() const
{
    return m_network->connected() && m_camera->active() && !m_streaming && !m_receiving;
}

QString StreamManager::status() const
{
    return m_status;
}

int StreamManager::targetWidth() const
{
    return m_targetSize.width();
}

int StreamManager::targetHeight() const
{
    return m_targetSize.height();
}

int StreamManager::targetFps() const
{
    return m_targetFps;
}

double StreamManager::sendFps() const
{
    return m_sendFps;
}

double StreamManager::receiveFps() const
{
    return m_receiveFps;
}

double StreamManager::sendMbps() const
{
    return m_sendMbps;
}

double StreamManager::receiveMbps() const
{
    return m_receiveMbps;
}

int StreamManager::droppedFrames() const
{
    return m_droppedFrames;
}

int StreamManager::processingDrops() const
{
    return m_processingDrops;
}

int StreamManager::networkDrops() const
{
    return m_networkDrops;
}

double StreamManager::processingMs() const
{
    return m_processingMs;
}

quint64 StreamManager::missingFrames() const
{
    return m_missingFrames;
}

qint64 StreamManager::lastFrameTimestamp() const
{
    return m_lastFrameTimestamp;
}


//
void StreamManager::configureStream(int width, int height, int fps)
{
    if (m_streaming)
        return;

    if (width < 1 || width > 1920 || height < 1 || height > 1080 || fps < 1 || fps > 30)
    {
        setStatus("Invalid stream settings");
        return;
    }

    m_targetSize = QSize(width, height);
    m_targetFps = fps;

    emit settingsChanged();

    qInfo() << "[Stream] Configured: "
            << width << "x" << height
            << fps << "FPS";
}

void StreamManager::startStreaming()
{
    if (!canStart())
        return;

    ++m_generation;

    m_nextSequence = 0;
    m_nextFrameDeadlineNs = 0;

    resetStatistics();

    m_frameTimer.invalidate();

    if (!m_network->sendStreamStart())
    {
        setStatus("Failed to start stream");
        return;
    }

    m_streaming = true;

    setStatus("Streaming raw RGB24 video");

    qInfo() << "[Stream] Started";
}

void StreamManager::stopStreaming()
{
    if (!m_streaming)
        return;

    m_streaming = false;

    ++m_generation;

    m_frameTimer.invalidate();

    if (m_network->connected() && !m_network->sendStreamStop())
    {
        m_network->disconnectPeer();
    }

    resetStatistics();

    setStatus("Streaming stopped");

    qInfo() << "[Stream] Stopped";
}

void StreamManager::onCapturedFrame(const QVideoFrame &frame)
{
    if (!m_streaming || !m_network->connected() || !frame.isValid())
    {
        return;
    }

    const qint64 intervalNs = 1000000000LL / m_targetFps;

    if (!m_frameTimer.isValid())
    {
        m_frameTimer.start();
        m_nextFrameDeadlineNs = 0;
    }

    const qint64 now = m_frameTimer.nsecsElapsed();

    if (now < m_nextFrameDeadlineNs)
        return;

    const qint64 missedIntervals = (now - m_nextFrameDeadlineNs) / intervalNs;

    m_nextFrameDeadlineNs += (missedIntervals + 1) * intervalNs;

    const quint64 sequence = m_nextSequence++;

    if (m_processingBusy)
    {
        ++m_processingDrops;
        ++m_droppedFrames;
        return;
    }

    if (!m_network->canSendVideoFrame())
    {
        ++m_networkDrops;
        ++m_droppedFrames;
        return;
    }

    m_processingBusy = true;

    const qint64 timestamp = QDateTime::currentMSecsSinceEpoch();

    emit processFrameRequested(frame, m_targetSize, m_generation, sequence, timestamp);
}

void StreamManager::setRemoteVideoSink(QVideoSink *sink)
{
    m_remoteSink = sink;
}

void StreamManager::onReceivedFrame(const QImage &image, quint64 sequence, qint64 timestamp)
{
    if (!m_receiving || image.isNull())
        return;

    if (sequence < m_expectedSequence)
        return;

    if (sequence > m_expectedSequence)
    {
        m_missingFrames += sequence - m_expectedSequence;
    }

    m_expectedSequence = sequence + 1;

    m_lastFrameTimestamp = timestamp;

    if (m_remoteSink)
    {
        const QVideoFrame frame(image);

        if (frame.isValid())
            m_remoteSink->setVideoFrame(frame);
    }

    ++m_receivedFrames;

    m_receivedBytes += qint64(image.width()) * image.height() * 3 + ImageCodec::MetadataSize + Protocol::VideoMetadataSize + Protocol::HeaderSize;
}

void StreamManager::onRemoteStreamStarted()
{
    if (m_receiving)
        return;

    if (m_streaming)
        stopStreaming();

    if (!m_network->connected())
        return;

    resetStatistics();

    m_receiving = true;

    setStatus("Receiving raw RGB24 video");

    qInfo() << "[Stream] Remote stream started";
}

void StreamManager::onRemoteStreamStopped()
{
    m_receiving = false;

    if (m_remoteSink)
    {
        m_remoteSink->setVideoFrame(QVideoFrame());
    }

    resetStatistics();

    setStatus("Remote stream stopped");

    qInfo() << "[Stream] Remote stream stopped";
}

void StreamManager::onNetworkStateChanged()
{
    if (!m_network->connected())
    {
        m_streaming = false;
        m_receiving = false;
        ++m_generation;

        m_frameTimer.invalidate();

        if (m_remoteSink)
        {
            m_remoteSink->setVideoFrame(QVideoFrame());
        }

        resetStatistics();

        m_status = "Streaming stopped";
    }

    emit stateChanged();
}

void StreamManager::onCameraStateChanged()
{
    if (!m_camera->active() && m_streaming)
    {
        stopStreaming();
    }

    emit stateChanged();
}

void StreamManager::updateStatistics()
{
    const qint64 elapsed = m_statisticsClock.restart();

    if (elapsed <= 0)
        return;

    const double seconds = elapsed / 1000.0;

    m_sendFps = m_sentFrames / seconds;
    m_receiveFps = m_receivedFrames / seconds;

    m_sendMbps = (m_sentBytes * 8.0) / (seconds * 1000000.0);
    m_receiveMbps = (m_receivedBytes * 8.0) / (seconds * 1000000.0);

    m_sentFrames = 0;
    m_receivedFrames = 0;

    m_sentBytes = 0;
    m_receivedBytes = 0;

    m_processingMs = m_processedFrames > 0 ? m_totalProcessingUs / (1000.0 * m_processedFrames) : 0.0;

    m_totalProcessingUs = 0;
    m_processedFrames = 0;

    emit statisticsChanged();
}

void StreamManager::resetStatistics()
{
    m_sentFrames = 0;
    m_receivedFrames = 0;

    m_sentBytes = 0;
    m_receivedBytes = 0;

    m_droppedFrames = 0;

    m_sendFps = 0.0;
    m_receiveFps = 0.0;

    m_sendMbps = 0.0;
    m_receiveMbps = 0.0;

    m_statisticsClock.restart();

    m_processingDrops = 0;
    m_networkDrops = 0;

    m_expectedSequence = 0;
    m_missingFrames = 0;

    m_lastFrameTimestamp = 0;

    m_totalProcessingUs = 0;
    m_processedFrames = 0;

    m_processingMs = 0.0;

    emit statisticsChanged();
}

void StreamManager::setStatus(const QString &status)
{
    m_status = status;

    emit stateChanged();
}

void StreamManager::onFrameProcessed(QByteArray payload, quint64 generation, quint64 sequence, qint64 timestamp, qint64 processingTimeUs)
{
    m_processingBusy = false;

    if (generation != m_generation || !m_streaming || !m_network->connected())
    {
        return;
    }

    m_totalProcessingUs += processingTimeUs;
    ++m_processedFrames;

    if (!m_network->sendVideoPayload(payload, sequence, timestamp))
    {
        ++m_networkDrops;
        ++m_droppedFrames;
        return;
    }

    ++m_sentFrames;

    m_sentBytes += payload.size() + Protocol::VideoMetadataSize + Protocol::HeaderSize;
}

void StreamManager::onProcessingFailed(quint64 generation, QString error)
{
    m_processingBusy = false;

    if (generation != m_generation || !m_streaming)
    {
        return;
    }

    ++m_processingDrops;
    ++m_droppedFrames;

    qWarning() << "[FrameProcessor]"
               << error;
}


//