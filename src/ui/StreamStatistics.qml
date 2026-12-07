
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

GroupBox {
    id: root

    required property QtObject stream

    title: "Stream statistics"

    GridLayout {
        anchors.fill: parent

        columns: 4

        columnSpacing: 10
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
            text: root.stream.sendMbps.toFixed(2) + " Mbps"
        }

        Label {
            text: "Download"
        }
        Label {
            text: root.stream.receiveMbps.toFixed(2) + " Mbps"
        }

        Label {
            text: "Processing"
        }
        Label {
            text: root.stream.processingMs.toFixed(2) + " ms"
        }

        Label {
            text: "Total drops"
        }
        Label {
            text: root.stream.droppedFrames
        }

        Label {
            text: "CPU drops"
        }
        Label {
            text: root.stream.processingDrops
        }

        Label {
            text: "Network drops"
        }
        Label {
            text: root.stream.networkDrops
        }

        Label {
            text: "Missing frames"
        }
        Label {
            text: root.stream.missingFrames
        }
    }
}
