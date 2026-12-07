#pragma once

#include <QObject>
#include <QString>
#include <QByteArray>
#include <QTcpServer>
#include <QTcpSocket>
#include <QElapsedTimer>
#include <QTimer>
#include <QImage>
#include <QUrl>

#include "Protocol.h"

class NetworkManager : public QObject
{
    Q_OBJECT;

    Q_PROPERTY(QString status READ status NOTIFY stateChanged);
    Q_PROPERTY(bool connected READ connected NOTIFY stateChanged);
    Q_PROPERTY(bool busy READ busy NOTIFY stateChanged);

    public:
        explicit NetworkManager(QObject *parent = nullptr);

        QString status() const;
        bool connected() const;
        bool busy() const;

        bool canSendVideoFrame() const;
        // bool sendVideoFrame(const QImage &image);
        bool sendVideoPayload(const QByteArray &imagePayload, quint64 sequence, qint64 timestamp);
        bool sendStreamStart();
        bool sendStreamStop();

        Q_INVOKABLE void startListening(int port);
        Q_INVOKABLE void connectToPeer(const QString &host, int port);
        Q_INVOKABLE void disconnectPeer();

        Q_INVOKABLE void sendMessage(const QString &message);
        Q_INVOKABLE void pingPeer();

        Q_INVOKABLE void sendImage(const QUrl &fileUrl);

    signals:
        void stateChanged();

        void messageReceived(const QString &message);
        void messageSent(const QString &message);

        void pingResult(qint64 miliseconds);
        void pingTimedOut();

        void imageSent(const QImage &image);
        void imageReceived(const QImage &image);
        void imageError(const QString &error);
        void imageTransferred(bool outgoing, int width, int height);

        // void videoFrameReceived(const QImage &image);
        void videoFrameReceived(const QImage &image, quint64 sequence, qint64 timestamp);
        void remoteStreamStarted(); 
        void remoteStreamStopped(); 


    private slots:
        void onNewConnection();
        void onConnected();
        void onDisconnected();
        void onSocketError(QAbstractSocket::SocketError error);
        void onReadyRead();

    private:
        QTcpServer m_server;
        QTcpSocket *m_socket = nullptr;

        QString m_status = "Not Connected";

        QByteArray m_receiveBuffer;

        QElapsedTimer m_pingTimer;
        QTimer m_pingTimeout;

        QByteArray m_pendingPing;

        void configureSocket(QTcpSocket *socket);
        void releaseSocket();
        void setStatus(const QString &status);

        bool sendPacket(Protocol::MessageType type, const QByteArray &payload);
        void handleMessage(const Protocol::Message &message);
};