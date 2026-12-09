
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

GroupBox {
    id: root

    required property QtObject stream

    property bool compactLayout: false

    title: "Stream statistics"

    GridLayout {
        anchors.fill: parent

        columns: root.compactLayout ? 2 : 4

        columnSpacing: 10
        rowSpacing: 6

        Label {
            text: "Send FPS"
        }
        Label {
            text: root.stream.sendFps.toFixed(1)

            Layout.fillWidth: true
            horizontalAlignment: Text.AlignRight
        }

        Label {
            text: "Receive FPS"
        }
        Label {
            text: root.stream.receiveFps.toFixed(1)

            Layout.fillWidth: true
            horizontalAlignment: Text.AlignRight
        }

        Label {
            text: "Upload"
        }
        Label {
            text: root.stream.sendMbps.toFixed(2) + " Mbps"

            Layout.fillWidth: true
            horizontalAlignment: Text.AlignRight
        }

        Label {
            text: "Download"
        }
        Label {
            text: root.stream.receiveMbps.toFixed(2) + " Mbps"

            Layout.fillWidth: true
            horizontalAlignment: Text.AlignRight
        }

        Label {
            text: "Processing"
        }
        Label {
            text: root.stream.processingMs.toFixed(2) + " ms"

            Layout.fillWidth: true
            horizontalAlignment: Text.AlignRight
        }

        Label {
            text: "Total drops"
        }
        Label {
            text: root.stream.droppedFrames

            Layout.fillWidth: true
            horizontalAlignment: Text.AlignRight
        }

        Label {
            text: "CPU drops"
        }
        Label {
            text: root.stream.processingDrops

            Layout.fillWidth: true
            horizontalAlignment: Text.AlignRight
        }

        Label {
            text: "Network drops"
        }
        Label {
            text: root.stream.networkDrops

            Layout.fillWidth: true
            horizontalAlignment: Text.AlignRight
        }

        Label {
            text: "Missing frames"
        }
        Label {
            text: root.stream.missingFrames

            Layout.fillWidth: true
            horizontalAlignment: Text.AlignRight
        }
    }
}
