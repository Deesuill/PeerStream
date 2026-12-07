
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: root

    width: 1200
    height: 850

    minimumWidth: 800
    minimumHeight: 700

    visible: true
    title: "PeerStream"

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24

        spacing: 12

        Label {
            text: "PeerStream"
            font.pixelSize: 32
            font.bold: true

            Layout.alignment: Qt.AlignHCenter
        }

        Label {
            text: "Peer-to-peer video streaming"

            Layout.alignment: Qt.AlignHCenter
        }

        ConnectionPanel {
            Layout.fillWidth: true

            network: networkManager
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true

            spacing: 12

            MultimediaPanel {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 600

                network: networkManager
                camera: cameraManager
                stream: streamManager
            }

            ChatPanel {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 400

                network: networkManager
            }
        }
    }
}
