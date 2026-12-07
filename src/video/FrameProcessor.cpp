#include "FrameProcessor.h"
#include "ImageCodec.h"

#include <QElapsedTimer>

FrameProcessor::FrameProcessor(QObject *parent) : QObject(parent)
{
}

void FrameProcessor::processFrame(QVideoFrame frame, QSize targetSize, quint64 generation, quint64 sequence, qint64 timestamp)
{
    QElapsedTimer timer;
    timer.start();

    if (!frame.isValid())
    {
        emit processingFailed(generation, "Invalid video frame");
        return;
    }

    QImage image = frame.toImage();

    if (image.isNull())
    {
        emit processingFailed(generation, "Frame Conversion Failed");
        return;
    }

    if (image.width() > targetSize.width() || image.height() > targetSize.height())
    {
        image = image.scaled(targetSize, Qt::KeepAspectRatio, Qt::FastTransformation);
    }

    QString error;

    QByteArray payload = ImageCodec::serialize(image, error);

    if (payload.isEmpty())
    {
        emit processingFailed(generation, error);
        return;
    }

    const qint64 processingTimeUs = timer.nsecsElapsed() / 1000.0;

    emit frameProcessed(payload, generation, sequence, timestamp, processingTimeUs);
}

