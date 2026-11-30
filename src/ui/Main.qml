import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: root

    width: 900
    height: 600

    minimumWidth: 400
    minimumHeight: 500

    visible: true
    title: "PeerStream"

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width - 40, 480)
        spacing: 16

        Label {
            text: "PeerStream"
            font.pixelSize: 36
            font.bold: true
            Layout.alignment: Qt.AlignHCenter
        }

        Label {
            text: "Peer-to-peer video streaming"
            font.pixelSize: 16
            Layout.alignment: Qt.AlignHCenter 
        }

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: "#808080"
        }

        Label {
            text: "Peer address"
        }

        TextField {
            id: hostInput

            Layout.fillWidth: true
            
            text: "127.0.0.1"
            placeholderText: "Enter peer IP address"

            enabled: !networkManager.busy
        }

        Label {
            text: "Port"
        }

        TextField {
            id: portInput

            Layout.fillWidth: true

            text: "5000"
            placeholderText: "Enter port"

            validator: IntValidator {
                bottom: 1
                top: 65535
            }

            enabled: !networkManager.busy
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Button {
                text: "Listen"
                Layout.fillWidth: true

                enabled: !networkManager.busy && portInput.acceptableInput

                onClicked: {
                    networkManager.startListening(
                        Number(portInput.text)
                    )
                }
            }
        }

        Button {
            text: "Connect"
            Layout.fillWidth: true
            
            enabled: !networkManager.busy
                && portInput.acceptableInput
                && hostInput.text.trim().length > 0

            onClicked: {
                networkManager.connectToPeer(
                    hostInput.text,
                    Number(portInput.text)
                )
            }
        }

        Button {
            text: "Disconnect / Stop"
            Layout.fillWidth: true

            enabled: networkManager.busy

            onClicked: networkManager.disconnectPeer()
        }

        Rectangle {
            Layout.fillWidth: true

            height: 1
            color: "#808080"
        }

        RowLayout {
            Layout.fillWidth: true

            Rectangle {
                width: 12
                height: 12
                radius: 6

                color: networkManager.connected
                    ? "#22c55e"
                    : networkManager.busy
                        ? "#eab308"
                        : "#ef4444"
            }

            Label {
                text: networkManager.status
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
            }
        }
    }
}
