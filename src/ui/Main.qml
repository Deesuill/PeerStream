import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: root

    width: 900
    height: 600

    minimumWidth: 400
    minimumHeight: 500

    visible: true
    title: "PeerStream"

    ColumnLayout {
        anchors.centerIn: parent
        spacing: 16

        Label {
            text: "PeerStream"
            font.pixelSize: 36
            font.bold: true
            Layout.alignment: Qt.AlignCenter
        }

        Label {
            text: "Peer-to-peer video streaming"
            font.pixelSize: 16
            Layout.alignment: Qt.AlignCenter 
        }

        Label {
            text: "Status: Not Connected"
            Layout.alignment: Qt.AlignCenter
        }

        Button {
            text: "Exit"
            Layout.alignment: Qt.AlignCenter

            onClicked: Qt.quit()
        }
    }
}
