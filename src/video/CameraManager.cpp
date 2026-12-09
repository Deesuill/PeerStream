#include "CameraManager.h"

#include <QDebug>
#include <QImage>
#include <QCoreApplication>
#include <QPermissions>

CameraManager::CameraManager(QObject *parent) : QObject(parent)
{
    m_captureSession.setCamera(&m_camera);

    connect(
        &m_mediaDevices,
        &QMediaDevices::videoInputsChanged,
        this,
        &CameraManager::refreshCameras
    );

    connect(
        &m_camera,
        &QCamera::activeChanged,
        this,
        [this](bool active)
        {
            resetStatistics();

            if (active)
            {
                m_fpsTimer.start();
                setStatus("Camera active");
            }
            else
            {
                setStatus("Camera stopped");
            }

            emit activeChanged();
        }
    );

    connect(
        &m_camera,
        &QCamera::errorOccurred,
        this,
        &CameraManager::onCameraError
    );

    refreshCameras();
}

QStringList CameraManager::cameras() const
{
    return m_cameraNames;
}

bool CameraManager::active() const
{
    return m_camera.isActive();
}

QString CameraManager::status() const
{
    return m_status;
}

double CameraManager::fps() const
{
    return m_fps;
}

int CameraManager::frameWidth() const
{
    return m_frameWidth;
}

int CameraManager::frameHeight() const
{
    return m_frameHeight;
}

void CameraManager::refreshCameras()
{
    if (!cameraPermissionGranted())
    {
        m_devices.clear();
        m_cameraNames.clear();

        setStatus("Camera permission denied");

        emit camerasChanged();
        return;
    }

    m_devices = QMediaDevices::videoInputs();

    m_cameraNames.clear();

    for (const QCameraDevice &device : m_devices)
    {
        m_cameraNames.append(device.description());

        qInfo() << "[Camera] Found:"
                << device.description()
                << device.id();
    }

    if(m_camera.isActive())
    {
        bool currentDeviceAvailable = false;

        for (const QCameraDevice &device : m_devices)
        {
            if (device.id() == m_camera.cameraDevice().id())
            {
                currentDeviceAvailable = true;
                break;
            }
        }

        if (!currentDeviceAvailable)
            stopCamera();
    }

    if (m_devices.isEmpty())
    {
        setStatus("No cameras found");
    }
    else if (!active())
    {
        setStatus(QString("%1 camera(s) available").arg(m_devices.size()));
    }

    emit camerasChanged();
}

void CameraManager::setVideoSink(QVideoSink *sink)
{
    if (m_videoSink == sink)
    {
        return;
    }

    if (m_videoSink)
    {
        QObject::disconnect(m_videoSink.data(), nullptr, this, nullptr);
    }

    m_captureSession.setVideoSink(sink);

    m_videoSink = sink;

    if (m_videoSink)
    {
        connect(
            m_videoSink.data(),
            &QVideoSink::videoFrameChanged,
            this,
            &CameraManager::onFrameChanged
        );
    }
}

void CameraManager::startCamera(int index)
{
    if (!cameraPermissionGranted())
    {
        requestCameraPermission();
        return;
    }
    if (active())
        return;
        
    if (index < 0 || index >= m_devices.size())
    {
        setStatus("Invalid camera selection");
        return;
    }

    if (!m_videoSink)
    {
        setStatus("Video output not initialized");
        return;
    }

    const QCameraDevice device = m_devices.at(index);

    m_camera.setCameraDevice(device);

    m_camera.setCameraFormat(QCameraFormat());

    resetStatistics();

    setStatus("Starting camera...");

    qInfo() << "[Camera] Starting: "
            << device.description();

    m_camera.start();
}

void CameraManager::stopCamera()
{
    m_camera.stop();

    resetStatistics();

    if (m_videoSink)
    {
        m_videoSink->setVideoFrame(QVideoFrame());
    }

    setStatus("Camera stopped");

    qInfo() << "[Camera] Stopped";
}

void CameraManager::onFrameChanged(const QVideoFrame &frame)
{
    if (!active() || !frame.isValid())
        return;

    bool resolutionChanged = false;
    
    if (m_frameWidth != frame.width() || m_frameHeight != frame.height())
    {
        m_frameWidth = frame.width();
        m_frameHeight = frame.height();
        
        resolutionChanged = true;

        qInfo() << "[Camera] Resolution:"
                << m_frameWidth << "x" << m_frameHeight;

    }

    ++m_frameCount;

    if (!m_fpsTimer.isValid())
    {
        m_fpsTimer.start();
    }

    const qint64 elapsed = m_fpsTimer.elapsed();

    if(elapsed >= 1000)
    {
        m_fps = m_frameCount * 1000.0 / elapsed;
        m_frameCount = 0;

        m_fpsTimer.restart();
        
        emit statisticsChanged();
    }
    else if (resolutionChanged)
    {
        emit statisticsChanged();
    }

    emit frameCaptured(frame);
}

void CameraManager::onCameraError(QCamera::Error error, const QString &errorString)
{
    if (error == QCamera::NoError)
        return;

    stopCamera();

    setStatus("Camera error: " + errorString);

    qWarning() << "[Camera]" << errorString;
}

void CameraManager::setStatus(const QString &status)
{
    if (m_status == status)
        return;

    m_status = status;

    emit statusChanged();
}

void CameraManager::resetStatistics()
{
    m_frameCount = 0;
    m_fps = 0.0;
    m_frameWidth = 0;
    m_frameHeight = 0;
    m_fpsTimer.invalidate();
    
    emit statisticsChanged();
}

bool CameraManager::cameraPermissionGranted() const
{
    #ifdef Q_OS_ANDROID
        return qApp->checkPermission(QCameraPermission{}) == Qt::PermissionStatus::Granted;
    #else
        return true;
    #endif
}

bool CameraManager::permissionPending() const
{
    return m_permissionpending;
}

void CameraManager::requestCameraPermission()
{
    #ifdef Q_OS_ANDROID
        if(m_permissionpending)
            return;

        if (cameraPermissionGranted())
        {
            refreshCameras();
            emit permissionChanged();
            return;
        }

        m_permissionpending = true;

        emit permissionChanged();

        setStatus("Requesting camera permission");

        qApp->requestPermission(QCameraPermission{}, this,
            [this](const QPermission &permission)
            {
                m_permissionpending = false;

                if (permission.status() == Qt::PermissionStatus::Granted)
                {
                    refreshCameras();
                    setStatus("Camera permission granted");
                }
                else
                {
                    setStatus("Camera permission denied");
                }

                emit permissionChanged();
            });
    #else
        refreshCameras();
        emit permissionChanged();
    #endif
}


//
