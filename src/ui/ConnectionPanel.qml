
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

GroupBox {
    id: root

    required property QtObject network

    property bool compactLayout: false
    property int touchTargetSize: 32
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
                Layout.minimumHeight: root.touchTargetSize

                text: "127.0.0.1"
                placeholderText: "Peer IP address"

                inputMethodHints: Qt.ImhUrlCharactersOnly

                enabled: !root.network.busy
            }

            TextField {
                id: portInput

                Layout.preferredWidth: root.compactLayout ? 88 : 100
                Layout.minimumHeight: root.touchTargetSize

                text: "5000"
                placeholderText: "Port"

                horizontalAlignment: Text.AlignHCenter
                inputMethodHints: Qt.ImhDigitsOnly

                validator: IntValidator {
                    bottom: 1
                    top: 65535
                }

                enabled: !root.network.busy
            }
        }

        GridLayout {
            Layout.fillWidth: true

            columns: root.compactLayout && width < 330 ? 2 : 3
            columnSpacing: root.compactLayout ? 6 : 10
            rowSpacing: 6

            Button {
                text: "Listen"

                Layout.fillWidth: true
                Layout.minimumHeight: root.touchTargetSize

                enabled: !root.network.busy
                         && portInput.acceptableInput

                onClicked: root.network.startListening(
                    Number(portInput.text)
                )
            }

            Button {
                text: "Connect"

                Layout.fillWidth: true
                Layout.minimumHeight: root.touchTargetSize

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
                Layout.minimumHeight: root.touchTargetSize

                enabled: root.network.busy

                onClicked: root.network.disconnectPeer()
            }
        }

        RowLayout {
            Layout.fillWidth: true

            Rectangle {
                Layout.preferredWidth: 12
                Layout.preferredHeight: 12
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

                Layout.minimumHeight: root.touchTargetSize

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

                visible: !root.compactLayout

                color: "#808080"
                font.pixelSize: 12
            }
        }
    }
}
