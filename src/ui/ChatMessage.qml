
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    required property string author
    required property string message
    required property string timestamp

    height: messageContent.implicitHeight + 20

    radius: 6

    color: root.author === "You"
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
                text: root.author

                color: "#374151"

                font.bold: true
            }

            Item {
                Layout.fillWidth: true
            }

            Label {
                text: root.timestamp

                color: "#6b7280"

                font.pixelSize: 11
            }
        }

        Label {
            text: root.message

            Layout.fillWidth: true

            color: "#111827"

            textFormat: Text.PlainText
            wrapMode: Text.WrapAnywhere
        }
    }
}
