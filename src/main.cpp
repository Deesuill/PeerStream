#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QObject>

#include "network/NetworkManager.h"
#include "video/ImageProvider.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    app.setApplicationName("PeerStream");
    app.setApplicationVersion("0.1.0");

    NetworkManager networkManager;

    QQmlApplicationEngine engine;

    auto *imageProvider = new ImageProvider();

    engine.addImageProvider("peerstream", imageProvider);

    QObject::connect(
        &networkManager,
        &NetworkManager::imageSent,
        &engine,
        [imageProvider](const QImage &image)
        {
            imageProvider->setLocalImage(image);
        }
    );

    QObject::connect(
        &networkManager,
        &NetworkManager::imageReceived,
        &engine,
        [imageProvider](const QImage &image)
        {
            imageProvider->setRemoteImage(image);
        }
    );

    engine.rootContext()->setContextProperty(
        "networkManager",
        &networkManager
    );

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        [](){
            QCoreApplication::exit(-1);
        },
        Qt::QueuedConnection
    );

    engine.loadFromModule("PeerStream", "Main");

    return app.exec();
}
