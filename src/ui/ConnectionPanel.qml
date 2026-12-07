
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

GroupBox {
    id: root

    required property QtObject network

    property string latencyText: "-"

    title: "Connection"

    Connections {
        target: root.network

        function onPingResult(milliseconds) {
            root.latencyText = milliseconds + " ms"
        }

        function onPingTimedOut() {
            root.latencyText = "Timeout"
        }

        function onStateChanged() {
            if (!root.network.connected)
                root.latencyText = "-"
        }
    }

    ColumnLayout {
        anchors.fill: parent

        spacing: 10

        RowLayout {
            Layout.fillWidth: true

            TextField {
                id: hostInput

                Layout.fillWidth: true

                text: "127.0.0.1"
                placeholderText: "Peer IP address"

                enabled: !root.network.busy
            }

            TextField {
                id: portInput

                Layout.preferredWidth: 100

                text: "5000"
                placeholderText: "Port"

                validator: IntValidator {
                    bottom: 1
                    top: 65535
                }

                enabled: !root.network.busy
            }
        }

        RowLayout {
            Layout.fillWidth: true

            Button {
                text: "Listen"

                Layout.fillWidth: true

                enabled: !root.network.busy
                         && portInput.acceptableInput

                onClicked: root.network.startListening(
                    Number(portInput.text)
                )
            }

            Button {
                text: "Connect"

                Layout.fillWidth: true

                enabled: !root.network.busy
                         && portInput.acceptableInput
                         && hostInput.text.trim().length > 0

                onClicked: root.network.connectToPeer(
                    hostInput.text,
                    Number(portInput.text)
                )
            }

            Button {
                text: "Disconnect"

                Layout.fillWidth: true

                enabled: root.network.busy

                onClicked: root.network.disconnectPeer()
            }
        }

        RowLayout {
            Layout.fillWidth: true

            Rectangle {
                width: 12
                height: 12
                radius: 6

                color: root.network.connected
                       ? "#22c55e"
                       : root.network.busy
                         ? "#eab308"
                         : "#ef4444"
            }

            Label {
                text: root.network.status

                Layout.fillWidth: true

                wrapMode: Text.WordWrap
                textFormat: Text.PlainText
            }
        }

        RowLayout {
            Layout.fillWidth: true

            Button {
                text: "Ping peer"

                enabled: root.network.connected

                onClicked: root.network.pingPeer()
            }

            Label {
                text: "RTT: " + root.latencyText
            }

            Item {
                Layout.fillWidth: true
            }

            Label {
                text: "PSVP v2"

                color: "#808080"
                font.pixelSize: 12
            }
        }
    }
}
