#pragma once

#include <QImage>
#include <QByteArray>
#include <QString>
#include <QtGlobal>

namespace ImageCodec
{
    inline constexpr qsizetype MetadataSize = 9;
    inline constexpr quint32 MaxDimension = 4096;

    enum class PixelFormat : quint8
    {
        RGB24 = 0x01
    };

    QByteArray serialize(const QImage &image, QString &error);

    QImage deserialize(const QByteArray &payload, QString &error);
}