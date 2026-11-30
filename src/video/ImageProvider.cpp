#include "ImageProvider.h"

#include <QMutexLocker>

ImageProvider::ImageProvider() : QQuickImageProvider(QQuickImageProvider::Image)
{
}

void ImageProvider::setLocalImage(const QImage &image)
{
    QMutexLocker locker(&m_mutex);

    m_localImage = image;
}

void ImageProvider::setRemoteImage(const QImage &image)
{
    QMutexLocker locker(&m_mutex);
    
    m_remoteImage = image;
}

QImage ImageProvider::requestImage(const QString &id, QSize *size, const QSize &requestedSize)
{
    QImage image;

    {
        QMutexLocker locker(&m_mutex);

        const QString source = id.section('/', 0, 0);

        if (source == "local")
            image = m_localImage;
        else if (source == "remote")
            image = m_remoteImage;
    }

    if (size)
        *size = image.size();

    if (!image.isNull() && requestedSize.isValid())
    {
        return image.scaled(requestedSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }

    return image;
}

