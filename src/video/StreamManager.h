#pragma once

#include <QObject>
#include <QString>
#include <QImage>
#include <QSize>
#include <QPointer>
#include <QTimer>
#include <QElapsedTimer>
#include <QVideoFrame>
#include <QVideoSink>
#include <QThread>

#include "FrameProcessor.h"

class CameraManager;
class NetworkManager;

class StreamManager : public QObject
{
    Q_OBJECT;

    Q_PROPERTY(bool streaming READ streaming NOTIFY stateChanged)
    Q_PROPERTY(bool receiving READ receiving NOTIFY stateChanged)
    Q_PROPERTY(bool canStart READ canStart NOTIFY stateChanged)
    Q_PROPERTY(QString status READ status NOTIFY stateChanged)
    Q_PROPERTY(int targetWidth READ targetWidth NOTIFY settingsChanged)
    Q_PROPERTY(int targetHeight READ targetHeight NOTIFY settingsChanged)
    Q_PROPERTY(int targetFps READ targetFps NOTIFY settingsChanged)
    Q_PROPERTY(double sendFps  READ sendFps NOTIFY statisticsChanged)
    Q_PROPERTY(double receiveFps READ receiveFps NOTIFY statisticsChanged)
    Q_PROPERTY(double sendMbps READ sendMbps NOTIFY statisticsChanged)
    Q_PROPERTY(double receiveMbps READ receiveMbps NOTIFY statisticsChanged)
    Q_PROPERTY(int droppedFrames READ droppedFrames NOTIFY statisticsChanged)

    Q_PROPERTY(int processingDrops READ processingDrops NOTIFY statisticsChanged)
    Q_PROPERTY(int networkDrops READ networkDrops NOTIFY statisticsChanged)
    Q_PROPERTY(double processingMs READ processingMs NOTIFY statisticsChanged)
    Q_PROPERTY(quint64 missingFrames READ missingFrames NOTIFY statisticsChanged)
    Q_PROPERTY(qint64 lastFrameTimestamp READ lastFrameTimestamp NOTIFY statisticsChanged)

    public:
        explicit StreamManager(CameraManager *camera, NetworkManager *network, QObject *parent = nullptr);

        bool streaming() const;
        bool receiving() const;
        bool canStart() const;
        QString status() const;
        int targetWidth() const;
        int targetHeight() const;
        int targetFps() const;
        double sendFps() const;
        double receiveFps() const;
        double sendMbps() const;
        double receiveMbps() const;
        int droppedFrames() const;

        Q_INVOKABLE void startStreaming();
        Q_INVOKABLE void stopStreaming(); 
        Q_INVOKABLE void configureStream(int width, int height, int fps);
        Q_INVOKABLE void setRemoteVideoSink(QVideoSink *sink);

        ~StreamManager() override;

        int processingDrops() const;
        int networkDrops() const;

        double processingMs() const;
        quint64 missingFrames() const;
        qint64 lastFrameTimestamp() const;

    signals:
        void stateChanged();
        void settingsChanged();
        void statisticsChanged();

        void processFrameRequested(QVideoFrame frame, QSize targetSize, quint64 generation, quint64 sequence, qint64 timestamp);

    private slots:
        void onCapturedFrame(const QVideoFrame &frame);
        void onReceivedFrame(const QImage &image, quint64 sequence, qint64 timestamp);

        void onRemoteStreamStarted();
        void onRemoteStreamStopped();

        void onNetworkStateChanged();
        void onCameraStateChanged();
        
        void updateStatistics();

        void onFrameProcessed(QByteArray payload, quint64 generation, quint64 sequence, qint64 timestamp, qint64 processingTimeUs);
        void onProcessingFailed(quint64 generation, QString error);

    private:
        CameraManager *m_camera;
        NetworkManager *m_network;

        QPointer<QVideoSink> m_remoteSink;

        bool m_streaming = false;
        bool m_receiving = false;

        QString m_status = "Streaming Stopped";

        QSize m_targetSize{320, 240};
        int m_targetFps = 15;

        QElapsedTimer m_frameTimer;
        QElapsedTimer m_statisticsClock;

        QTimer m_statisticsTimer;

        int m_sentFrames = 0;
        int m_receivedFrames = 0;

        int m_droppedFrames = 0;

        qint64 m_sentBytes = 0;
        qint64 m_receivedBytes = 0;

        double m_sendFps = 0.0;
        double m_receiveFps = 0.0;

        double m_sendMbps = 0.0;
        double m_receiveMbps = 0.0;

        void setStatus(const QString &status);
        void resetStatistics();

        //
        QThread m_processingThread;
        FrameProcessor *m_processor = nullptr;

        bool m_processingBusy = false;

        quint64 m_generation = 0;
        quint64 m_nextSequence = 0;

        quint64 m_expectedSequence = 0;
        quint64 m_missingFrames = 0;

        qint64 m_lastFrameTimestamp = 0;
        
        int m_processingDrops = 0;
        int m_networkDrops = 0;

        qint64 m_totalProcessingUs = 0;
        int m_processedFrames = 0;

        double m_processingMs = 0.0;

        qint64 m_nextFrameDeadlineNs = 0;
};