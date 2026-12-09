#include "NetworkManager.h"

#include "../video/ImageCodec.h"

#include <QHostAddress>
#include <QDebug>
#include <QtEndian>
#include <QRandomGenerator>
#include <QImageReader>
#include <cstring>

NetworkManager::NetworkManager(QObject *parent) : QObject(parent)
{
    connect(&m_server, &QTcpServer::newConnection, this, &NetworkManager::onNewConnection);
    
    m_pingTimeout.setSingleShot(true);
    
    connect(&m_pingTimeout, &QTimer::timeout, this, [this](){
        m_pendingPing.clear();
        m_pingTimer.invalidate();

        qWarning() << "[PING] Timeout";
        emit pingTimedOut();
    });
}

QString NetworkManager::status() const
{
    return m_status;
}

bool NetworkManager::connected() const
{
    return m_socket && m_socket->state() == QAbstractSocket::ConnectedState;
}

bool NetworkManager::busy() const
{
    return m_server.isListening() || m_socket != nullptr;
}

void NetworkManager::setStatus(const QString &status)
{
    m_status = status;

    qInfo() << "[Network]" << m_status;

    emit stateChanged();
}

void NetworkManager::startListening(int port)
{
    if (busy())
        return;

    if (port < 1 || port > 65535)
    {
        setStatus("Invalid port");
        return;
    }

    if(!m_server.listen(QHostAddress::AnyIPv4, port))
    {
        setStatus("Listen failed: " + m_server.errorString());
        return;
    }

    setStatus(QString("Listening on port %1").arg(port));
}

void NetworkManager::connectToPeer(const QString &host, int port)
{
    if (busy())
        return;

    if (host.trimmed().isEmpty() || port <1 || port > 65535)
    {
        setStatus("Invalid address or port");
        return;
    }

    configureSocket(new QTcpSocket(this));

    setStatus(
        QString("Connecting to %1:%2...")
        .arg(host)
        .arg(port)
    );

    m_socket -> connectToHost(host.trimmed(), port);
}

void NetworkManager::onNewConnection()
{
    QTcpSocket *incoming = m_server.nextPendingConnection();

    if(!incoming)
        return;

    if (m_socket)
    {
        incoming -> abort();
        incoming -> deleteLater();
        return;
    }

    m_server.close();

    while(m_server.hasPendingConnections())
    {
        QTcpSocket *extra = m_server.nextPendingConnection();
        extra->abort();
        extra->deleteLater();
    }

    configureSocket(incoming);

    onConnected();
}

void NetworkManager::configureSocket(QTcpSocket *socket)
{
    m_socket = socket;
    m_socket -> setParent(this);
    m_socket -> setReadBufferSize(256*1024);

    connect(m_socket, &QTcpSocket::connected, this, &NetworkManager::onConnected);

    connect(m_socket, &QTcpSocket::disconnected, this, &NetworkManager::onDisconnected);

    connect(m_socket, &QTcpSocket::errorOccurred, this, &NetworkManager::onSocketError);

    connect(m_socket, &QTcpSocket::readyRead, this, &NetworkManager::onReadyRead);
}

void NetworkManager::onConnected()
{
    if (!m_socket)
        return;

    setStatus(
        QString("Connected to %1:%2")
        .arg(m_socket->peerAddress().toString())
        .arg(m_socket->peerPort())
    );

    if (m_socket && m_socket->bytesAvailable() > 0)
        onReadyRead();
}

void NetworkManager::onDisconnected()
{
    releaseSocket();
    setStatus("Peer disconnected");
}

void NetworkManager::onSocketError(QAbstractSocket::SocketError error)
{
    if(!m_socket)
        return;

    if (error == QAbstractSocket::RemoteHostClosedError)
        return;
    
    const QString message = m_socket->errorString();

    releaseSocket();

    setStatus("Socket error: " + message);
}

void NetworkManager::disconnectPeer()
{
    m_server.close();

    releaseSocket();

    setStatus("Not connected");
}

void NetworkManager::releaseSocket()
{
    m_receiveBuffer.clear();

    m_pendingPing.clear();
    m_pingTimer.invalidate();
    m_pingTimeout.stop();

    if (!m_socket)
        return;

    QTcpSocket *socket = m_socket;
    m_socket = nullptr;

    QObject::disconnect(socket, nullptr, this, nullptr);

    socket->abort();
    socket->deleteLater();
}

void NetworkManager::sendMessage(const QString &message)
{
    if (!connected() || message.trimmed().isEmpty())
        return;

    const QByteArray payload = message.toUtf8();
    
    if (!sendPacket(Protocol::MessageType::Text, payload))
    {
        return;
    }

    qInfo() << "[TX][TEXT]" << message;

    emit messageSent(message);
}

void NetworkManager::onReadyRead()
{
    QTcpSocket *socket = m_socket;

    if (!m_socket)
        return;

    constexpr qint64 ReadChunkSize = 64 * 1024;

    while( m_socket == socket && socket->bytesAvailable() > 0)
    {
        const QByteArray chunk = socket->read(ReadChunkSize);

        if (chunk.isEmpty())
            break;

        m_receiveBuffer.append(chunk);

        while(m_socket == socket)
        {
            Protocol::Message message;
            QString error;

            const auto result = Protocol::deserialize(m_receiveBuffer, message, error);

            if(result == Protocol::ParseResult::Incomplete)
                break;

            if(result == Protocol::ParseResult::Invalid)
            {
                releaseSocket();
                setStatus("Protocol error: " + error);
                return;
            }

            handleMessage(message);
        }
    }
}

bool NetworkManager::sendPacket(Protocol::MessageType type, const QByteArray &payload)
{
    if (!connected())
        return false;

    const QByteArray packet = Protocol::serialize(type, payload);

    if (packet.isEmpty())
    {
        qWarning() << "[Protocol] Serialization failed";
        return false;
    }

    constexpr qint64 MaxQueuedBytes = 16 * 1024 * 1024;

    if (m_socket-> bytesToWrite() + packet.size() > MaxQueuedBytes)
    {
        qWarning() << "[Network] Send buffer full";
        return false;
    }

    const qint64 written = m_socket->write(packet);

    if (written != packet.size())
    {
        releaseSocket();
        setStatus("Failed to queue complete packet");
        return false;
    }

    return true;
}

void NetworkManager::handleMessage(const Protocol::Message &message)
{
    switch(message.type)
    {
        case Protocol::MessageType::Text:
        {
            const QString text = QString::fromUtf8(message.payload);

            qInfo() << "[RX][TEXT]" << text;

            emit messageReceived(text);
            break;
        }

        case Protocol::MessageType::Ping:
        {
           qInfo() << "[RX][PING]";
           
           if (sendPacket(Protocol::MessageType::Pong, message.payload))
           {
                qInfo() << "[TX][PONG]";
           }
           break;
        }

        case Protocol::MessageType::Pong:
        {
            if (m_pendingPing.isEmpty() || message.payload != m_pendingPing)
            {
                break;
            }

            const qint64 elapsed = m_pingTimer.elapsed();

            m_pingTimeout.stop();
            m_pingTimer.invalidate();
            m_pendingPing.clear();

            qInfo() << "[RX][PONG]" << elapsed << "ms";

            emit pingResult(elapsed);
            break;
        }

        case Protocol::MessageType::Image:
        {
            QString error;

            const QImage image = ImageCodec::deserialize(message.payload, error);

            if(image.isNull())
            {
                releaseSocket();
                setStatus("Protocol error: " + error);
                emit imageError(error);
                return;
            }

            qInfo() << "[RX][IMAGE]"
                    << image.width() << "x" << image.height()
                    << message.payload.size() << "bytes";

            emit imageReceived(image);

            emit imageTransferred(false, image.width(), image.height());
            break;
        }

        case Protocol::MessageType::VideoFrame:
        {
            const quint64 sequence = qFromBigEndian<quint64>(message.payload.constData());
            const qint64 timestamp = qFromBigEndian<qint64>(message.payload.constData() + 8);

            const QByteArray imagePayload = message.payload.mid(Protocol::VideoMetadataSize);

            QString error;

            const QImage image = ImageCodec::deserialize(imagePayload, error);

            if (image.isNull())
            {
                releaseSocket();
                setStatus("Protocol error: " + error);
                return;
            }

            emit videoFrameReceived(image, sequence, timestamp);

            break;
        }

        case Protocol::MessageType::StartStream:
        {
            qInfo() << "[RX][START_STREAM]";
            emit remoteStreamStarted();
            break;
        }

        case Protocol::MessageType::StopStream:
        {
            qInfo() << "[RX][STOP_STREAM]";
            emit remoteStreamStopped();
            break;
        }

        default:
        {
            releaseSocket();
            setStatus("Unsupported message type");
            break;
        }
    }
}

void NetworkManager::pingPeer()
{
    if(!connected())
        return;

    if(!m_pendingPing.isEmpty())
        return;

    const quint64 token = QRandomGenerator::global()->generate64();

    QByteArray payload(8, '\0');
    qToBigEndian<quint64>(token, payload.data());

    m_pendingPing = payload;

    m_pingTimer.start();
    m_pingTimeout.start(5000);

    if(!sendPacket(Protocol::MessageType::Ping, payload))
    {
        m_pendingPing.clear();
        m_pingTimer.invalidate();
        m_pingTimeout.stop();

        return;
    }

    qInfo() << "[TX][PING]";
}

void NetworkManager::sendImage(const QUrl &fileUrl)
{
    if (!connected())
    {
        emit imageError("No connected peer");
        return;
    }

    QString imagePath;

    if (fileUrl.isLocalFile())
    {
        imagePath = fileUrl.toLocalFile();
    }
    #ifdef Q_OS_ANDROID
    else if (fileUrl.scheme() == "content")
    {
        imagePath = fileUrl.toString();
    }
    #endif
    else
    {
        emit imageError("Unsupported image URL");
        return;
    }

    QImageReader reader(imagePath);

    reader.setAutoTransform(true);

    const QSize size = reader.size();

    if(!size.isValid() || 
        size.width() > (ImageCodec::MaxDimension) ||
        size.height() > (ImageCodec::MaxDimension)) 
    {
        emit imageError("Invalid or oversized image");
        return;
    }

    const quint64 rawSize = quint64(size.width()) * size.height() * 3 + ImageCodec::MetadataSize;

    if (rawSize > Protocol::MaxPayloadSize)
    {
        emit imageError("Image Exceeds maximum payload size");
        return ;
    }

    const QImage image = reader.read();

    if (image.isNull())
    {
        emit imageError(reader.errorString());
        return;
    }

    QString error;

    const QByteArray payload = ImageCodec::serialize(image, error);

    if(payload.isEmpty())
    {
        emit imageError(error);
        return;
    }

    if (!sendPacket(Protocol::MessageType::Image, payload))
    {
        emit imageError("Failed to queue image");
        return;
    }

    qInfo() << "[TX][IMAGE]"
            << image.width() << "x" << image.height()
            << payload.size() << "bytes";

    emit imageSent(image.convertToFormat(QImage::Format_RGB888));

    emit imageTransferred(true, image.width(), image.height());
}

// Video
bool NetworkManager::canSendVideoFrame() const
{
    return connected() && m_socket->bytesToWrite() == 0;
}

bool NetworkManager::sendVideoPayload(const QByteArray &imagePayload, quint64 sequence, qint64 timestamp)
{
    if (!canSendVideoFrame())
        return false;

    if (imagePayload.size() < 12 || imagePayload.size() > Protocol::MaxPayloadSize - Protocol::VideoMetadataSize)
    {
        return false;
    }

    QByteArray payload;

    payload.resize(Protocol::VideoMetadataSize + imagePayload.size());

    qToBigEndian<quint64>(sequence, payload.data());

    qToBigEndian<qint64>(timestamp, payload.data()+8);

    std::memcpy(payload.data() + Protocol::VideoMetadataSize, imagePayload.constData(), imagePayload.size());

    return sendPacket(Protocol::MessageType::VideoFrame, payload);
}

bool NetworkManager::sendStreamStart()
{
    return sendPacket(Protocol::MessageType::StartStream, QByteArray());
}
bool NetworkManager::sendStreamStop()
{
    return sendPacket(Protocol::MessageType::StopStream, QByteArray());
}
//
