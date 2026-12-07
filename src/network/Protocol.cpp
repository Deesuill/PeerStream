#include "Protocol.h"

#include <QtEndian>

namespace Protocol
{
    namespace
    {
        bool validPayloadSize(MessageType type, quint32 size)
        {
            if (size > MaxPayloadSize)
                return false;

            switch(type)
            {
                case MessageType::Text:
                    return size > 0 && size <= MaxTextSize;
                case MessageType::Ping:
                case MessageType::Pong:
                    return size == 8;
                case MessageType::Image:
                    return size >= 12 && size <= MaxPayloadSize;
                case MessageType::VideoFrame:
                    return size >= VideoMetadataSize + 12 && size <= MaxPayloadSize;
                case MessageType::StartStream:
                case MessageType::StopStream:
                    return size == 0;
                default:
                    return false;
            }
        }
    }
    QByteArray serialize(MessageType type, const QByteArray &payload)
    {
        if (payload.size() > MaxPayloadSize)
            return {};

        const quint32 payloadSize = static_cast<quint32>(payload.size());

        if (!validPayloadSize(type, payloadSize))
            return {};

        QByteArray packet(HeaderSize, '\0');

        char *data = packet.data();

        //Bytes 0-3: Magic Number
        //Byte 4: Protocol Version
        //Byte 5: Message Type
        //Bytes 6-9: Payload Length
        //Bytes 10+: Payload
        qToBigEndian<quint32>(Magic, data);
        data[4] = static_cast<char>(Version);
        data[5] = static_cast<char>(type);
        qToBigEndian<quint32>(payloadSize, data + 6);
        packet.append(payload);

        return packet;
    }

    ParseResult deserialize(QByteArray &buffer, Message &message, QString &error)
    {
        error.clear();

        if(buffer.size() < HeaderSize)
            return ParseResult::Incomplete;

        const char *data = buffer.constData();

        const quint32 magic = qFromBigEndian<quint32>(data);
        const quint8 version = static_cast<quint8>(data[4]);
        const MessageType type = static_cast<MessageType>(static_cast<quint8>(data[5]));
        const quint32 payloadSize = qFromBigEndian<quint32>(data + 6);
        
        if (magic != Magic)
        {
            error = "Invalid magic number";
            return ParseResult::Invalid;
        }

        if (version != Version)
        {
            error = "Unsupported protocol version";
            return ParseResult::Invalid;
        }

        if (!validPayloadSize(type, payloadSize))
        {
            error = "Invalid message type or payload size";
            return ParseResult::Invalid;
        }

        const qsizetype totalSize = HeaderSize + payloadSize;

        if (buffer.size() < totalSize)
            return ParseResult::Incomplete;

        message.type = type;


        message.payload = buffer.mid(HeaderSize, payloadSize);

        buffer.remove(0, totalSize);

        return ParseResult::Complete;
    }
}