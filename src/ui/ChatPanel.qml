
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

GroupBox {
    id: root

    required property QtObject network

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

        ListView {
            id: messageList

            Layout.fillWidth: true
            Layout.fillHeight: true

            model: messageModel

            spacing: 6

            clip: true

            ScrollBar.vertical: ScrollBar {}

            delegate: ChatMessage {
                width: ListView.view.width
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

                enabled: root.network.connected

                maximumLength: 4096

                onAccepted: root.sendCurrentMessage()
            }

            Button {
                text: "Send"

                enabled: root.network.connected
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
