
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtMultimedia

ColumnLayout {
    id: root

    required property QtObject camera

    spacing: 8

    RowLayout {
        Layout.fillWidth: true

        ComboBox {
            id: cameraSelector

            Layout.fillWidth: true

            model: root.camera.cameras

            enabled: !root.camera.active

            displayText: count > 0
                         ? currentText
                         : "No cameras available"
        }

        Button {
            text: "Refresh"

            enabled: !root.camera.active

            onClicked: root.camera.refreshCameras()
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

            Component.onCompleted: {
                root.camera.setVideoSink(
                    cameraPreview.videoSink
                )
            }
        }

        Label {
            anchors.centerIn: parent

            text: "Camera stopped"

            color: "#aaaaaa"

            visible: !root.camera.active
        }
    }

    RowLayout {
        Layout.fillWidth: true

        Button {
            text: "Start camera"

            Layout.fillWidth: true

            enabled: !root.camera.active
                     && cameraSelector.currentIndex >= 0

            onClicked: root.camera.startCamera(
                cameraSelector.currentIndex
            )
        }

        Button {
            text: "Stop camera"

            Layout.fillWidth: true

            enabled: root.camera.active

            onClicked: root.camera.stopCamera()
        }
    }

    RowLayout {
        Layout.fillWidth: true

        Rectangle {
            width: 10
            height: 10
            radius: 5

            color: root.camera.active
                   ? "#22c55e"
                   : "#808080"
        }

        Label {
            text: root.camera.status

            Layout.fillWidth: true

            wrapMode: Text.WordWrap
            textFormat: Text.PlainText
        }
    }

    RowLayout {
        Layout.fillWidth: true

        Label {
            text: root.camera.active
                  ? "Resolution: "
                    + root.camera.frameWidth
                    + " × "
                    + root.camera.frameHeight
                  : "Resolution: —"
        }

        Item {
            Layout.fillWidth: true
        }

        Label {
            text: "FPS: " + root.camera.fps.toFixed(1)
        }
    }
}
