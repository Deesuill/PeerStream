#include "NetworkManager.h"

#include <QHostAddress>
#include <QDebug>

NetworkManager::NetworkManager(QObject *parent) : QObject(parent)
{
    connect(&m_server, &QTcpServer::newConnection, this, &NetworkManager::onNewConnection);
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

    if (message.contains('\n') || message.contains('\r'))
        return;
    
    QByteArray data = message.toUtf8();

    if (data.size() > 65536)
        return;

    data.append('\n');

    const qint64 written = m_socket-> write(data);

    if (written != data.size())
    {
        if (connected())
        {
            releaseSocket();
            setStatus("Failed to queue complete message.");
        }

        return;
    }

    qInfo() << "[TX]" << message;

    emit messageSent(message);
}

void NetworkManager::onReadyRead()
{
    if (!m_socket)
        return;

    m_receiveBuffer.append(m_socket->readAll());

    while (true)
    {
        const qsizetype delimiterIndex = m_receiveBuffer.indexOf('\n');

        if (delimiterIndex == -1)
            break;

        if (delimiterIndex > 65536)
        {
            releaseSocket();
            setStatus("Protocol error: Message too large");
            return;
        }

        QByteArray messageData = m_receiveBuffer.left(delimiterIndex);

        m_receiveBuffer.remove(0, delimiterIndex + 1);

        QString message = QString::fromUtf8(messageData);

        qInfo() << "[RX]" << message;

        emit messageReceived(message);
    }

    if (m_receiveBuffer.size() > 65536)
    {
        releaseSocket();
        setStatus("Protocol error: Receive buffer too large");
    }
}