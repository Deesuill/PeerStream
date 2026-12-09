
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

GroupBox {
    id: root

    required property QtObject network
    required property QtObject camera
    required property QtObject stream

    property bool compactLayout: false
    property int touchTargetSize: 32

    title: "Multimedia"

    Connections {
        target: root.network

        function onRemoteStreamStarted() {
            multimediaTabs.currentIndex = 2
        }
    }

    ColumnLayout {
        anchors.fill: parent

        spacing: 8

        TabBar {
            id: multimediaTabs

            Layout.fillWidth: true
            Layout.minimumHeight: root.touchTargetSize

            TabButton {
                text: "Camera"
            }

            TabButton {
                text: "Images"
            }

            TabButton {
                text: "Live stream"
            }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true

            currentIndex: multimediaTabs.currentIndex

            CameraPanel {
                camera: root.camera
                compactLayout: root.compactLayout
                touchTargetSize: root.touchTargetSize
            }

            ImagePanel {
                network: root.network
                compactLayout: root.compactLayout
                touchTargetSize: root.touchTargetSize
            }

            StreamPanel {
                camera: root.camera
                stream: root.stream
                compactLayout: root.compactLayout
                touchTargetSize: root.touchTargetSize
            }
        }
    }
}
