#pragma once

#include <QQuickImageProvider>
#include <QImage>
#include <QMutex>

class ImageProvider : public QQuickImageProvider
{
    public:
        ImageProvider();

        void setLocalImage(const QImage &image);
        void setRemoteImage(const QImage &image);

        QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;

    private:
        QImage m_localImage;
        QImage m_remoteImage;

        QMutex m_mutex;
};