
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs

ScrollView {
    id: root

    required property QtObject network

    property bool compactLayout: false
    property int touchTargetSize: 32

    property int localImageRevision: 0
    property int remoteImageRevision: 0

    property string imageStatus: "No images transferred"

    clip: true
    contentWidth: availableWidth

    ScrollBar.horizontal.policy: ScrollBar.AlwaysOff

    Connections {
        target: root.network

        function onImageTransferred(outgoing, width, height) {
            if (outgoing)
                root.localImageRevision++
            else
                root.remoteImageRevision++

            root.imageStatus =
                (outgoing ? "Sent: " : "Received: ")
                + width + " × " + height + " — RGB24"
        }

        function onImageError(error) {
            root.imageStatus = "Error: " + error
        }
    }

    ColumnLayout {
        width: root.availableWidth
        height: Math.max(root.availableHeight, implicitHeight)

        spacing: 8

        TabBar {
            id: imageTabs

            Layout.fillWidth: true
            Layout.minimumHeight: root.touchTargetSize

            visible: root.compactLayout

            TabButton {
                text: "Sent"
            }

            TabButton {
                text: "Received"
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true

            visible: !root.compactLayout
                     || imageTabs.currentIndex === 0

            Label {
                text: "Last sent image"

                font.bold: true
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: root.compactLayout ? 220 : 120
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
                            ? "image://peerstream/local/"
                              + root.localImageRevision
                            : ""
                }

                Label {
                    anchors.centerIn: parent

                    text: "No image sent"

                    color: "#aaaaaa"

                    visible: root.localImageRevision === 0
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true

            visible: !root.compactLayout
                     || imageTabs.currentIndex === 1

            Label {
                text: "Last received image"

                font.bold: true
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: root.compactLayout ? 220 : 120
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
                            ? "image://peerstream/remote/"
                              + root.remoteImageRevision
                            : ""
                }

                Label {
                    anchors.centerIn: parent

                    text: "No image received"

                    color: "#aaaaaa"

                    visible: root.remoteImageRevision === 0
                }
            }
        }

        Button {
            text: "Select & send image"

            Layout.fillWidth: true
            Layout.minimumHeight: root.touchTargetSize

            enabled: root.network.connected

            onClicked: imageDialog.open()
        }

        Label {
            text: root.imageStatus

            Layout.fillWidth: true

            wrapMode: Text.WordWrap
            textFormat: Text.PlainText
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
            root.network.sendImage(selectedFile)
        }
    }
}
