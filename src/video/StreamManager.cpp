#include "StreamManager.h"

#include "CameraManager.h"
#include "ImageCodec.h"

#include "../network/NetworkManager.h"
#include "../network/Protocol.h"

#include <QDebug>

StreamManager::StreamManager(CameraManager *camera, NetworkManager *network, QObject *parent) : QObject(parent),m_camera(camera),m_network(network)
{
    connect(m_camera, &CameraManager::frameCaptured, this, &StreamManager::onCapturedFrame);
    connect(m_camera, &CameraManager::activeChanged, this, &StreamManager::onCameraStateChanged);
    connect(m_network, &NetworkManager::videoFrameReceived, this, &StreamManager::onReceivedFrame);
    connect(m_network, &NetworkManager::remoteStreamStarted, this, &StreamManager::onRemoteStreamStarted);
    connect(m_network, &NetworkManager::remoteStreamStopped, this, &StreamManager::onRemoteStreamStopped);
    connect(m_network, &NetworkManager::stateChanged, this, &StreamManager::onNetworkStateChanged);

    m_statisticsTimer.setInterval(1000);
    connect(&m_statisticsTimer, QTimer::timeout, this, &StreamManager::updateStatistics);

    m_statisticsClock.start();
    m_statisticsTimer.start();
}