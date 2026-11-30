
#include "ImageCodec.h"

#include "../network/Protocol.h"

#include <QtEndian>
#include <cstring>

namespace ImageCodec
{
    QByteArray serialize(
        const QImage &image,
        QString &error)
    {
        error.clear();

        if (image.isNull())
        {
            error = "Invalid image";
            return {};
        }

        const quint32 width = image.width();
        const quint32 height = image.height();

        if (width > MaxDimension ||
            height > MaxDimension)
        {
            error = "Image dimensions too large";
            return {};
        }

        const quint64 pixelBytes =
            quint64(width) * height * 3;

        const quint64 totalSize =
            MetadataSize + pixelBytes;

        if (totalSize > Protocol::MaxPayloadSize)
        {
            error = "Image exceeds maximum payload size";
            return {};
        }

        const QImage rgbImage =
            image.convertToFormat(QImage::Format_RGB888);

        if (rgbImage.isNull())
        {
            error = "Image conversion failed";
            return {};
        }

        QByteArray payload(
            static_cast<qsizetype>(totalSize),
            '\0'
        );

        char *data = payload.data();

        // Bytes 0-3: Width
        qToBigEndian<quint32>(width, data);

        // Bytes 4-7: Height
        qToBigEndian<quint32>(height, data + 4);

        // Byte 8: Pixel format
        data[8] = static_cast<char>(PixelFormat::RGB24);

        const qsizetype rowBytes =
            qsizetype(width) * 3;

        // Bytes 9 onwards: Packed RGB pixels
        for (quint32 y = 0; y < height; ++y)
        {
            std::memcpy(
                data + MetadataSize + y * rowBytes,
                rgbImage.constScanLine(y),
                rowBytes
            );
        }

        return payload;
    }

    QImage deserialize(
        const QByteArray &payload,
        QString &error)
    {
        error.clear();

        if (payload.size() < MetadataSize ||
            payload.size() > Protocol::MaxPayloadSize)
        {
            error = "Invalid image payload size";
            return {};
        }

        const char *data = payload.constData();

        const quint32 width =
            qFromBigEndian<quint32>(data);

        const quint32 height =
            qFromBigEndian<quint32>(data + 4);

        const auto format =
            static_cast<PixelFormat>(
                static_cast<quint8>(data[8])
            );

        if (width == 0 || height == 0 ||
            width > MaxDimension ||
            height > MaxDimension)
        {
            error = "Invalid image dimensions";
            return {};
        }

        if (format != PixelFormat::RGB24)
        {
            error = "Unsupported pixel format";
            return {};
        }

        const quint64 expectedSize =
            MetadataSize + quint64(width) * height * 3;

        if (quint64(payload.size()) != expectedSize)
        {
            error = "Image payload size mismatch";
            return {};
        }

        QImage image(
            static_cast<int>(width),
            static_cast<int>(height),
            QImage::Format_RGB888
        );

        if (image.isNull())
        {
            error = "Failed to allocate image";
            return {};
        }

        const qsizetype rowBytes =
            qsizetype(width) * 3;

        for (quint32 y = 0; y < height; ++y)
        {
            std::memcpy(
                image.scanLine(y),
                data + MetadataSize + y * rowBytes,
                rowBytes
            );
        }

        return image;
    }
}
