
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

GroupBox {
    id: root

    required property QtObject network
    required property QtObject camera
    required property QtObject stream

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
            }

            ImagePanel {
                network: root.network
            }

            StreamPanel {
                camera: root.camera
                stream: root.stream
            }
        }
    }
}
