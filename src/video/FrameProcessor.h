#pragma once

#include <QObject>
#include <QImage>
#include <QByteArray>
#include <QVideoFrame>
#include <QSize>
#include <QString>
#include <QtGlobal>

class FrameProcessor : public QObject
{
    Q_OBJECT

    public:
        explicit FrameProcessor(QObject *parent = nullptr);

    public slots:
        void processFrame(QVideoFrame frame, QSize targetSize, quint64 generation, quint64 sequence, qint64 timestamp);

    signals:
        void frameProcessed(QByteArray payload, quint64 generation, quint64 sequence, qint64 timestamp, qint64 processingTimeUs);
        void processingFailed(quint64 generation, QString error);
};