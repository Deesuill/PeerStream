
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

GroupBox {
    id: root

    required property QtObject stream

    title: "Stream statistics"

    GridLayout {
        anchors.fill: parent

        columns: 2

        columnSpacing: 16
        rowSpacing: 6

        Label {
            text: "Send FPS"
        }

        Label {
            text: root.stream.sendFps.toFixed(1)
        }

        Label {
            text: "Receive FPS"
        }

        Label {
            text: root.stream.receiveFps.toFixed(1)
        }

        Label {
            text: "Upload"
        }

        Label {
            text: root.stream.sendMbps.toFixed(2)
                  + " Mbps"
        }

        Label {
            text: "Download"
        }

        Label {
            text: root.stream.receiveMbps.toFixed(2)
                  + " Mbps"
        }

        Label {
            text: "Dropped frames"
        }

        Label {
            text: root.stream.droppedFrames
        }
    }
}
