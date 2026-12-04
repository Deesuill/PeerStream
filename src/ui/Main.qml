import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import QtMultimedia

ApplicationWindow {
    id: root

    width: 1200
    height: 850

    minimumWidth: 800
    minimumHeight: 700

    visible: true
    title: "PeerStream"

    property string latencyText: "-"
    property int localImageRevision: 0
    property int remoteImageRevision: 0

    property string imageStatus: "No images transferred"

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

        function onPingResult(milliseconds) {
            root.latencyText = milliseconds + " ms"
        }

        function onPingTimedOut() {
            root.latencyText = "Timeout"
        }

        function onStateChanged() {
            if (!networkManager.connected)
                root.latencyText = "-"
        }

        function onImageTransferred(outgoing, width, height) {
            if (outgoing)
                root.localImageRevision++
            else
                root.remoteImageRevision++

            root.imageStatus = (outgoing ? "Sent: " : "Received: ")
                + width + " × " + height + " — RGB24"
        }

        function onRemoteStreamStarted() {
            multimediaTabs.currentIndex = 2
        }

        function onImageError(error) {
            root.imageStatus = "Error: " + error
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

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 12

            GroupBox {
                title: "Multimedia"

                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 600

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8

                    TabBar {
                        id: multimediaTabs
                        Layout.fillWidth: true

                        TabButton { text: "Camera" }
                        TabButton { text: "Images" }
                        TabButton { text: "Live stream" }
                    }

                    StackLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        currentIndex: multimediaTabs.currentIndex

                        // Camera tab
                        ColumnLayout {
                            spacing: 8

                            RowLayout {
                                Layout.fillWidth: true

                                ComboBox {
                                    id: cameraSelector
                                    Layout.fillWidth: true
                                    model: cameraManager.cameras
                                    enabled: !cameraManager.active
                                    displayText: count > 0 ? currentText : "No cameras available"
                                }

                                Button {
                                    text: "Refresh"
                                    enabled: !cameraManager.active
                                    onClicked: cameraManager.refreshCameras()
                                }
                            }

                            Rectangle {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                Layout.minimumHeight: 180
                                color: "#181818"
                                radius: 6
                                clip: true

                                VideoOutput {
                                    id: cameraPreview
                                    anchors.fill: parent
                                    anchors.margins: 4
                                    fillMode: VideoOutput.PreserveAspectFit

                                    Component.onCompleted: cameraManager.setVideoSink(cameraPreview.videoSink)
                                }

                                Label {
                                    anchors.centerIn: parent
                                    text: "Camera stopped"
                                    color: "#aaaaaa"
                                    visible: !cameraManager.active
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true

                                Button {
                                    text: "Start camera"
                                    Layout.fillWidth: true
                                    enabled: !cameraManager.active && cameraSelector.currentIndex >= 0
                                    onClicked: cameraManager.startCamera(cameraSelector.currentIndex)
                                }

                                Button {
                                    text: "Stop camera"
                                    Layout.fillWidth: true
                                    enabled: cameraManager.active
                                    onClicked: cameraManager.stopCamera()
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true

                                Rectangle {
                                    width: 10
                                    height: 10
                                    radius: 5
                                    color: cameraManager.active ? "#22c55e" : "#808080"
                                }

                                Label {
                                    text: cameraManager.status
                                    Layout.fillWidth: true
                                    wrapMode: Text.WordWrap
                                    textFormat: Text.PlainText
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true

                                Label {
                                    text: cameraManager.active
                                        ? "Resolution: " + cameraManager.frameWidth + " × " + cameraManager.frameHeight
                                        : "Resolution: —"
                                }

                                Item { Layout.fillWidth: true }

                                Label {
                                    text: "FPS: " + cameraManager.fps.toFixed(1)
                                }
                            }
                        }

                        // Images tab
                        ColumnLayout {
                            spacing: 8

                            Label {
                                text: "Last sent image"
                                font.bold: true
                            }

                            Rectangle {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                Layout.preferredHeight: 200
                                color: "#181818"
                                radius: 6
                                clip: true

                                Image {
                                    anchors.fill: parent
                                    anchors.margins: 4
                                    fillMode: Image.PreserveAspectFit
                                    cache: false
                                    source: root.localImageRevision > 0
                                        ? "image://peerstream/local/" + root.localImageRevision
                                        : ""
                                }

                                Label {
                                    anchors.centerIn: parent
                                    text: "No image sent"
                                    color: "#aaaaaa"
                                    visible: root.localImageRevision === 0
                                }
                            }

                            Label {
                                text: "Last received image"
                                font.bold: true
                            }

                            Rectangle {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                Layout.preferredHeight: 200
                                color: "#181818"
                                radius: 6
                                clip: true

                                Image {
                                    anchors.fill: parent
                                    anchors.margins: 4
                                    fillMode: Image.PreserveAspectFit
                                    cache: false
                                    source: root.remoteImageRevision > 0
                                        ? "image://peerstream/remote/" + root.remoteImageRevision
                                        : ""
                                }

                                Label {
                                    anchors.centerIn: parent
                                    text: "No image received"
                                    color: "#aaaaaa"
                                    visible: root.remoteImageRevision === 0
                                }
                            }

                            Button {
                                text: "Select & send image"
                                Layout.fillWidth: true
                                enabled: networkManager.connected
                                onClicked: imageDialog.open()
                            }

                            Label {
                                text: root.imageStatus
                                Layout.fillWidth: true
                                wrapMode: Text.WordWrap
                                textFormat: Text.PlainText
                            }

                        }

                        // Live stream tab
                        ColumnLayout {
                            spacing: 8

                            Label {
                                text: "Remote live video"
                                font.bold: true
                            }

                            Rectangle {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                Layout.minimumHeight: 180
                                color: "#181818"
                                radius: 6
                                clip: true

                                VideoOutput {
                                    id: remoteVideoOutput
                                    anchors.fill: parent
                                    anchors.margins: 4
                                    fillMode: VideoOutput.PreserveAspectFit

                                    Component.onCompleted: streamManager.setRemoteVideoSink(remoteVideoOutput.videoSink)
                                }

                                Label {
                                    anchors.centerIn: parent
                                    text: streamManager.streaming
                                        ? "Transmitting local camera"
                                        : "Waiting for remote stream"
                                    color: "#aaaaaa"
                                    visible: !streamManager.receiving
                                }

                                Rectangle {
                                    anchors.top: parent.top
                                    anchors.left: parent.left
                                    anchors.margins: 10
                                    width: liveLabel.implicitWidth + 16
                                    height: liveLabel.implicitHeight + 8
                                    radius: 4
                                    color: "#cc111111"
                                    visible: streamManager.receiving

                                    Label {
                                        id: liveLabel
                                        anchors.centerIn: parent
                                        text: "● LIVE"
                                        color: "#ef4444"
                                        font.bold: true
                                    }
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true

                                ColumnLayout {
                                    Layout.fillWidth: true

                                    Label { text: "Target resolution" }

                                    ComboBox {
                                        id: resolutionSelector
                                        Layout.fillWidth: true
                                        model: ["320 x 240", "640 x 480", "1280 x 720", "1920 x 1080"]
                                        enabled: !streamManager.streaming
                                    }
                                }

                                ColumnLayout {
                                    Layout.fillWidth: true

                                    Label { text: "Target FPS" }

                                    ComboBox {
                                        id: fpsSelector
                                        Layout.fillWidth: true
                                        model: ["5", "10", "15", "20", "30"]
                                        currentIndex: 2
                                        enabled: !streamManager.streaming
                                    }
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true

                                Button {
                                    text: "Start streaming"
                                    Layout.fillWidth: true
                                    enabled: streamManager.canStart

                                    onClicked: {
                                        const dimensions = resolutionSelector.currentText.split(" x ")
                                        streamManager.configureStream(
                                            Number(dimensions[0]),
                                            Number(dimensions[1]),
                                            Number(fpsSelector.currentText)
                                        )
                                        streamManager.startStreaming()
                                    }
                                }

                                Button {
                                    text: "Stop streaming"
                                    Layout.fillWidth: true
                                    enabled: streamManager.streaming
                                    onClicked: streamManager.stopStreaming()
                                }
                            }

                            Label {
                                text: "Start the camera first"
                                visible: !cameraManager.active && !streamManager.receiving
                                color: "#808080"
                            }

                            RowLayout {
                                Layout.fillWidth: true

                                Rectangle {
                                    width: 10
                                    height: 10
                                    radius: 5
                                    color: streamManager.streaming || streamManager.receiving
                                        ? "#22c55e" : "#808080"
                                }

                                Label {
                                    text: streamManager.status
                                    Layout.fillWidth: true
                                    wrapMode: Text.WordWrap
                                    textFormat: Text.PlainText
                                }
                            }

                            GroupBox {
                                title: "Stream statistics"
                                Layout.fillWidth: true

                                GridLayout {
                                    anchors.fill: parent
                                    columns: 2
                                    columnSpacing: 16
                                    rowSpacing: 6

                                    Label { text: "Send FPS" }
                                    Label { text: streamManager.sendFps.toFixed(1) }

                                    Label { text: "Receive FPS" }
                                    Label { text: streamManager.receiveFps.toFixed(1) }

                                    Label { text: "Upload" }
                                    Label { text: streamManager.sendMbps.toFixed(2) + " Mbps" }

                                    Label { text: "Download" }
                                    Label { text: streamManager.receiveMbps.toFixed(2) + " Mbps" }

                                    Label { text: "Dropped frames" }
                                    Label { text: streamManager.droppedFrames }
                                }
                            }
                        }
                    }
                }
            }

            GroupBox {
                title: "Data transmission"

                Layout.preferredWidth: 400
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


    FileDialog {
        id: imageDialog

        title: "Select an image"

        fileMode: FileDialog.OpenFile

        nameFilters: [
            "Image files (*.png *.jpg *.jpeg *.bmp *.webp)",
            "All files (*)"
        ]

        onAccepted: {
            networkManager.sendImage(selectedFile)
        }
    }

}