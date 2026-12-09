
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

GroupBox {
    id: root

    required property QtObject network

    property bool compactLayout: false
    property int touchTargetSize: 32

    title: "Data transmission"

    function addMessage(author, message) {
        messageModel.append({
            "author": author,
            "message": message,
            "timestamp": Qt.formatTime(
                new Date(),
                "HH:mm:ss"
            )
        })

        messageList.positionViewAtEnd()
    }

    function sendCurrentMessage() {
        if (!root.network.connected)
            return

        if (messageInput.text.trim().length === 0)
            return

        root.network.sendMessage(messageInput.text)
    }

    Connections {
        target: root.network

        function onMessageReceived(message) {
            root.addMessage("Peer", message)
        }

        function onMessageSent(message) {
            root.addMessage("You", message)

            messageInput.clear()
            messageInput.forceActiveFocus()
        }
    }

    ListModel {
        id: messageModel
    }

    ColumnLayout {
        anchors.fill: parent

        spacing: 8

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: root.compactLayout ? 140 : 100

            ListView {
                id: messageList

                anchors.fill: parent

                model: messageModel

                spacing: 6

                clip: true

                ScrollBar.vertical: ScrollBar {}

                delegate: ChatMessage {
                    width: ListView.view.width
                }
            }

            Label {
                anchors.centerIn: parent

                text: "No messages yet"

                visible: messageModel.count === 0
            }
        }

        RowLayout {
            Layout.fillWidth: true

            TextField {
                id: messageInput

                Layout.fillWidth: true
                Layout.minimumHeight: root.touchTargetSize

                placeholderText: "Enter a message..."

                enabled: root.network.connected

                maximumLength: 4096

                onAccepted: root.sendCurrentMessage()
            }

            Button {
                text: "Send"

                Layout.minimumHeight: root.touchTargetSize

                enabled: root.network.connected
                         && messageInput.text.trim().length > 0

                onClicked: root.sendCurrentMessage()
            }
        }

        Button {
            text: "Clear history"

            Layout.fillWidth: root.compactLayout
            Layout.minimumHeight: root.touchTargetSize
            Layout.alignment: Qt.AlignRight

            enabled: messageModel.count > 0

            onClicked: messageModel.clear()
        }
    }
}
