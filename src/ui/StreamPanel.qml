
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtMultimedia

ColumnLayout {
    id: root

    required property QtObject camera
    required property QtObject stream

    spacing: 8

    function startStream() {
        const dimensions =
            resolutionSelector.currentText.split(" x ")

        root.stream.configureStream(
            Number(dimensions[0]),
            Number(dimensions[1]),
            Number(fpsSelector.currentText)
        )

        root.stream.startStreaming()
    }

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

            Component.onCompleted: {
                root.stream.setRemoteVideoSink(
                    remoteVideoOutput.videoSink
                )
            }
        }

        Label {
            anchors.centerIn: parent

            text: root.stream.streaming
                  ? "Transmitting local camera"
                  : "Waiting for remote stream"

            color: "#aaaaaa"

            visible: !root.stream.receiving
        }

        Rectangle {
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.margins: 10

            width: liveLabel.implicitWidth + 16
            height: liveLabel.implicitHeight + 8

            radius: 4

            color: "#cc111111"

            visible: root.stream.receiving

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

            Label {
                text: "Target resolution"
            }

            ComboBox {
                id: resolutionSelector

                Layout.fillWidth: true

                model: [
                    "320 x 240",
                    "640 x 480",
                    "1280 x 720",
                    "1920 x 1080"
                ]

                enabled: !root.stream.streaming
            }
        }

        ColumnLayout {
            Layout.fillWidth: true

            Label {
                text: "Target FPS"
            }

            ComboBox {
                id: fpsSelector

                Layout.fillWidth: true

                model: [
                    "5",
                    "10",
                    "15",
                    "20",
                    "30"
                ]

                currentIndex: 2

                enabled: !root.stream.streaming
            }
        }
    }

    RowLayout {
        Layout.fillWidth: true

        Button {
            text: "Start streaming"

            Layout.fillWidth: true

            enabled: root.stream.canStart

            onClicked: root.startStream()
        }

        Button {
            text: "Stop streaming"

            Layout.fillWidth: true

            enabled: root.stream.streaming

            onClicked: root.stream.stopStreaming()
        }
    }

    Label {
        text: "Start the camera first"

        visible: !root.camera.active
                 && !root.stream.receiving

        color: "#808080"
    }

    RowLayout {
        Layout.fillWidth: true

        Rectangle {
            width: 10
            height: 10
            radius: 5

            color: root.stream.streaming
                   || root.stream.receiving
                   ? "#22c55e"
                   : "#808080"
        }

        Label {
            text: root.stream.status

            Layout.fillWidth: true

            wrapMode: Text.WordWrap
            textFormat: Text.PlainText
        }
    }

    StreamStatistics {
        Layout.fillWidth: true

        stream: root.stream
    }
}
