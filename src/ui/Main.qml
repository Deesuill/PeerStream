
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: root

    width: 900
    height: 700

    minimumWidth: 400
    minimumHeight: 600

    visible: true
    title: "PeerStream"

   property string latencyText: "-"

    function addMessage(author, message) {
        messageModel.append({
            "author": author,
            "message": message,
            "timestamp": Qt.formatTime(new Date(), "HH:mm:ss")
        })

        messageList.positionViewAtEnd()
    }

    function sendCurrentMessage() {
        if (!networkManager.connected)
            return

        if (messageInput.text.trim().length === 0)
            return

        networkManager.sendMessage(messageInput.text)
    }

    Connections {
        target: networkManager

        function onMessageReceived(message) {
            root.addMessage("Peer", message)
        }

        function onMessageSent(message) {
            root.addMessage("You", message)
            messageInput.clear()
            messageInput.forceActiveFocus()
        }

        function onPingResult(miliseconds) {
            root.latencyText = miliseconds + " ms"
        }

        function onPingTimedOut() {
            root.latencyText = "Timeout"
        }

        function onStateChanged() {
            if (!networkManager.connected)
                root.latencyText = "-"
        }
    }

    ListModel {
        id: messageModel
    }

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

        GroupBox {
            title: "Connection"

            Layout.fillWidth: true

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

                        enabled: !networkManager.busy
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

                        enabled: !networkManager.busy
                    }
                }

                RowLayout {
                    Layout.fillWidth: true

                    Button {
                        text: "Listen"

                        Layout.fillWidth: true

                        enabled: !networkManager.busy
                                 && portInput.acceptableInput

                        onClicked: networkManager.startListening(
                            Number(portInput.text)
                        )
                    }

                    Button {
                        text: "Connect"

                        Layout.fillWidth: true

                        enabled: !networkManager.busy
                                 && portInput.acceptableInput
                                 && hostInput.text.trim().length > 0

                        onClicked: networkManager.connectToPeer(
                            hostInput.text,
                            Number(portInput.text)
                        )
                    }

                    Button {
                        text: "Disconnect"

                        Layout.fillWidth: true

                        enabled: networkManager.busy

                        onClicked: networkManager.disconnectPeer()
                    }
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

                RowLayout {
                    Layout.fillWidth: true

                    Button {
                        text: "Ping peer"

                        enabled: networkManager.connected

                        onClicked: networkManager.pingPeer()
                    }

                    Label {
                        text: "RTT: " + root.latencyText
                    }

                    Item {
                        Layout.fillWidth: true
                    }

                    Label {
                        text: "PSVP v1"

                        color: "#808080"
                        font.pixelSize: 12
                    }
                }
            }
        }

        GroupBox {
            title: "Data transmission"

            Layout.fillWidth: true
            Layout.fillHeight: true

            ColumnLayout {
                anchors.fill: parent

                spacing: 8

                ListView {
                    id: messageList

                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    model: messageModel

                    spacing: 6
                    clip: true

                    ScrollBar.vertical: ScrollBar {}

                    delegate: Rectangle {
                        required property string author
                        required property string message
                        required property string timestamp

                        width: messageList.width
                        height: messageContent.implicitHeight + 20

                        radius: 6

                        color: author === "You"
                               ? "#dbeafe"
                               : "#e5e7eb"

                        ColumnLayout {
                            id: messageContent

                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.top: parent.top
                            anchors.margins: 10

                            spacing: 4

                            RowLayout {
                                Layout.fillWidth: true

                                Label {
                                    text: author

                                    color: "#374151"
                                    font.bold: true
                                }

                                Item {
                                    Layout.fillWidth: true
                                }

                                Label {
                                    text: timestamp

                                    color: "#6b7280"
                                    font.pixelSize: 11
                                }
                            }

                            Label {
                                text: message

                                Layout.fillWidth: true

                                color: "#111827"

                                textFormat: Text.PlainText
                                wrapMode: Text.WrapAnywhere
                            }
                        }
                    }
                }

                Label {
                    text: "No messages yet"

                    visible: messageModel.count === 0

                    Layout.alignment: Qt.AlignHCenter
                }

                RowLayout {
                    Layout.fillWidth: true

                    TextField {
                        id: messageInput

                        Layout.fillWidth: true

                        placeholderText: "Enter a message..."

                        enabled: networkManager.connected

                        maximumLength: 4096

                        onAccepted: root.sendCurrentMessage()
                    }

                    Button {
                        text: "Send"

                        enabled: networkManager.connected
                                 && messageInput.text.trim().length > 0

                        onClicked: root.sendCurrentMessage()
                    }
                }

                Button {
                    text: "Clear history"

                    Layout.alignment: Qt.AlignRight

                    enabled: messageModel.count > 0

                    onClicked: messageModel.clear()
                }
            }
        }
    }
}
