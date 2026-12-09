#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QList>
#include <QCamera>
#include <QCameraDevice>
#include <QMediaDevices>
#include <QMediaCaptureSession>
#include <QVideoSink>
#include <QVideoFrame>
#include <QPointer>
#include <QElapsedTimer>

class CameraManager : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QStringList cameras READ cameras NOTIFY camerasChanged)
    Q_PROPERTY(bool active READ active NOTIFY activeChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(double fps READ fps NOTIFY statisticsChanged)
    Q_PROPERTY(int frameWidth READ frameWidth NOTIFY statisticsChanged)
    Q_PROPERTY(int frameHeight READ frameHeight NOTIFY statisticsChanged)
    Q_PROPERTY(bool cameraPermissionGranted READ cameraPermissionGranted NOTIFY permissionChanged)
    Q_PROPERTY(bool permissionPending READ permissionPending NOTIFY permissionChanged)

    public:
        explicit CameraManager(QObject *parent = nullptr);

        QStringList cameras() const;
        bool active() const;
        QString status() const;

        double fps() const;
        int frameWidth() const;
        int frameHeight() const;

        Q_INVOKABLE void refreshCameras();
        Q_INVOKABLE void startCamera(int index);
        Q_INVOKABLE void stopCamera();
        Q_INVOKABLE void setVideoSink(QVideoSink *sink);

        bool cameraPermissionGranted() const;
        bool permissionPending() const;

        Q_INVOKABLE void requestCameraPermission();

    signals:
        void camerasChanged();
        void activeChanged();
        void statusChanged();
        void statisticsChanged();

        void frameCaptured(const QVideoFrame &frame);

        void permissionChanged();

    private slots:
        void onFrameChanged(const QVideoFrame &frame);

        void onCameraError(QCamera::Error error, const QString &errorString);

    private:
        QMediaDevices m_mediaDevices;

        QList<QCameraDevice> m_devices;
        QStringList m_cameraNames;

        QCamera m_camera;
        QMediaCaptureSession m_captureSession;

        QPointer<QVideoSink> m_videoSink;

        QString m_status = "Camera stopped";

        QElapsedTimer m_fpsTimer;

        int m_frameCount = 0;
        double m_fps = 0.0;

        int m_frameWidth = 0;
        int m_frameHeight = 0;
        
        void setStatus(const QString &status);
        void resetStatistics();

        bool m_permissionpending = false;
};