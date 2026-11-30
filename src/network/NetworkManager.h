#pragma once

#include <QObject>
#include <QString>
#include <QTcpServer>
#include <QTcpSocket>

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

    signals:
        void stateChanged();

    private slots:
        void onNewConnection();
        void onConnected();
        void onDisconnected();
        void onSocketError(QAbstractSocket::SocketError error);

    private:
        QTcpServer m_server;
        QTcpSocket *m_socket = nullptr;

        QString m_status = "Not Connected";

        void configureSocket(QTcpSocket *socket);
        void releaseSocket();
        void setStatus(const QString &status);
};