#pragma once

#include <QByteArray>
#include <QString>
#include <QtGlobal>

namespace Protocol
{
    inline constexpr quint32 Magic = 0x50535650;
    inline constexpr quint8 Version = 2;
    inline constexpr qsizetype HeaderSize = 10;
    inline constexpr qsizetype VideoMetadataSize = 16;
    inline constexpr quint32 MaxPayloadSize = 8 * 1024 * 1024;
    inline constexpr quint32 MaxTextSize = 64 * 1024;

    enum class MessageType : quint8
    {
        Text        = 0x01,
        Ping        = 0x02,
        Pong        = 0x03,

        Image       = 0x10,
        VideoFrame  = 0x11,
        StreamInfo  = 0x12,
        StartStream = 0x13,
        StopStream  = 0x14
    };

    struct Message
    {
        MessageType type = MessageType::Text;
        QByteArray payload;
    };

    enum class ParseResult
    {
        Complete,
        Incomplete,
        Invalid
    };

    QByteArray serialize(MessageType type, const QByteArray &payload);

    ParseResult deserialize(QByteArray &buffer, Message &message, QString &error);
}