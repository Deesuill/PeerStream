
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtMultimedia

ScrollView {
    id: root

    required property QtObject camera

    property bool compactLayout: false
    property int touchTargetSize: 32

    clip: true
    contentWidth: availableWidth

    ScrollBar.horizontal.policy: ScrollBar.AlwaysOff

    ColumnLayout {
        width: root.availableWidth
        height: Math.max(root.availableHeight, implicitHeight)

        spacing: 8

        Button {
            text: root.camera.permissionPending
                  ? "Requesting camera permission..."
                  : "Grant camera permission"

            Layout.fillWidth: true
            Layout.minimumHeight: root.touchTargetSize

            visible: !root.camera.cameraPermissionGranted

            enabled: !root.camera.permissionPending

            onClicked: {
                root.camera.requestCameraPermission()
            }
        }

        RowLayout {
            Layout.fillWidth: true

            ComboBox {
                id: cameraSelector

                Layout.fillWidth: true
                Layout.minimumHeight: root.touchTargetSize

                model: root.camera.cameras

                enabled: root.camera.cameraPermissionGranted
                         && !root.camera.active

                displayText: count > 0
                             ? currentText
                             : "No cameras available"
            }

            Button {
                text: "Refresh"

                Layout.minimumHeight: root.touchTargetSize

                enabled: root.camera.cameraPermissionGranted
                         && !root.camera.active

                onClicked: root.camera.refreshCameras()
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: root.compactLayout ? 220 : 180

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

                text: root.camera.cameraPermissionGranted
                      ? "Camera stopped"
                      : "Camera permission required"

                color: "#aaaaaa"

                visible: !root.camera.active
            }
        }

        RowLayout {
            Layout.fillWidth: true

            Button {
                text: "Start camera"

                Layout.fillWidth: true
                Layout.minimumHeight: root.touchTargetSize

                enabled: root.camera.cameraPermissionGranted
                         && !root.camera.active
                         && cameraSelector.currentIndex >= 0

                onClicked: root.camera.startCamera(
                    cameraSelector.currentIndex
                )
            }

            Button {
                text: "Stop camera"

                Layout.fillWidth: true
                Layout.minimumHeight: root.touchTargetSize

                enabled: root.camera.active

                onClicked: root.camera.stopCamera()
            }
        }

        RowLayout {
            Layout.fillWidth: true

            Rectangle {
                Layout.preferredWidth: 10
                Layout.preferredHeight: 10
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
}
