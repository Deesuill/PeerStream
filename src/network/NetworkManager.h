#pragma once

#include <QObject>
#include <QString>
#include <QTcpServer>
#include <QTcpSocket>
#include <QByteArray>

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

        Q_INVOKABLE void startListening(int port);
        Q_INVOKABLE void connectToPeer(const QString &host, int port);
        Q_INVOKABLE void disconnectPeer();
        Q_INVOKABLE void sendMessage(const QString &message);

    signals:
        void stateChanged();
        void messageReceived(const QString &message);
        void messageSent(const QString &message);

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

        void configureSocket(QTcpSocket *socket);
        void releaseSocket();
        void setStatus(const QString &status);
};