
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: root

    width: 1200
    height: 850

    minimumWidth: Qt.platform.os === "android" ? 0 : 800
    minimumHeight: Qt.platform.os === "android" ? 0 : 700

    readonly property bool mobilePlatform: Qt.platform.os === "android"
    readonly property bool compactLayout: mobilePlatform || width < 900
    readonly property int touchTargetSize: compactLayout ? 48 : 32

    visible: true
    title: "PeerStream"

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: root.compactLayout ? 8 : 24

        spacing: root.compactLayout ? 6 : 12

        Label {
            text: "PeerStream"
            font.pixelSize: root.compactLayout ? 22 : 32
            font.bold: true

            Layout.alignment: Qt.AlignHCenter
        }

        Label {
            text: "Peer-to-peer video streaming"

            font.pixelSize: root.compactLayout ? 12 : 14

            Layout.alignment: Qt.AlignHCenter
        }

        ConnectionPanel {
            Layout.fillWidth: true

            network: networkManager
            compactLayout: root.compactLayout
            touchTargetSize: root.touchTargetSize
        }

        TabBar {
            id: workspaceTabs

            Layout.fillWidth: true
            Layout.minimumHeight: root.touchTargetSize

            visible: root.compactLayout

            TabButton {
                text: "Media"
            }

            TabButton {
                text: "Chat"
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true

            spacing: root.compactLayout ? 0 : 12

            MultimediaPanel {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 600

                visible: !root.compactLayout
                         || workspaceTabs.currentIndex === 0

                network: networkManager
                camera: cameraManager
                stream: streamManager
                compactLayout: root.compactLayout
                touchTargetSize: root.touchTargetSize
            }

            ChatPanel {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 400

                visible: !root.compactLayout
                         || workspaceTabs.currentIndex === 1

                network: networkManager
                compactLayout: root.compactLayout
                touchTargetSize: root.touchTargetSize
            }
        }
    }
}
