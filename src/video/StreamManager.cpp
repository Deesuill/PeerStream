#include "StreamManager.h"

#include "CameraManager.h"
#include "ImageCodec.h"

#include "../network/NetworkManager.h"
#include "../network/Protocol.h"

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
        return;

    const qint64 interval = (1000000000LL + m_targetFps - 1) / m_targetFps;

    if (m_frameTimer.isValid() && m_frameTimer.nsecsElapsed() < interval)
        return;

    m_frameTimer.start();

    if (!m_network->canSendVideoFrame())
    {
        ++m_droppedFrames;
        return;
    }

    QImage image = frame.toImage();

    if (image.isNull())
    {
        ++m_droppedFrames;
        return;
    }

    if (image.width() > m_targetSize.width() || image.height() > m_targetSize.height())
    {
        image = image.scaled(m_targetSize, Qt::KeepAspectRatio, Qt::FastTransformation);
    }

    image = image.convertToFormat(QImage::Format_RGB888);

    if (image.isNull())
    {
        ++m_droppedFrames;
        return;
    }

    if (!m_network->sendVideoFrame(image))
    {
        ++m_droppedFrames;
        return;
    }

    ++m_sentFrames;

    m_sentFrames += qint64(image.width()) * image.height() * 3 + ImageCodec::MetadataSize + Protocol::HeaderSize;
}

void StreamManager::setRemoteVideoSink(QVideoSink *sink)
{
    m_remoteSink = sink;
}

void StreamManager::onReceivedFrame(const QImage &image)
{
    if (!m_receiving || image.isNull())
        return;

    if (m_remoteSink)
    {
        const QVideoFrame frame(image);

        if (frame.isValid())
        {
            m_remoteSink->setVideoFrame(frame);
        }
    }
        ++m_receivedFrames;

        m_receivedBytes += qint64(image.width()) * image.height() + 3 + ImageCodec::MetadataSize + Protocol::HeaderSize;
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

    emit statisticsChanged();
}

void StreamManager::setStatus(const QString &status)
{
    m_status = status;

    emit stateChanged();
}

//