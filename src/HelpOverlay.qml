import QtQuick

// Every shortcut, shown with ?.
Rectangle {
    id: overlay
    signal closed()
    color: Qt.rgba(0, 0, 0, 0.72)

    MouseArea { anchors.fill: parent; onClicked: overlay.closed() }

    Rectangle {
        anchors.centerIn: parent
        width: 360
        height: content.implicitHeight + 48
        color: ui.card
        border.color: ui.line
        radius: theme.radius

        Column {
            id: content
            anchors.centerIn: parent
            width: parent.width - 48
            spacing: 12
            Text {
                text: qsTr("Shortcuts").toUpperCase()
                color: ui.muted
                font.family: ui.sans
                font.pixelSize: 11
                font.weight: Font.DemiBold
                font.letterSpacing: 2.4
            }
            Repeater {
                model: [
                    ["S", qsTr("Set the location on the map")],
                    ["Space", qsTr("Refresh the forecast")],
                    ["← →", qsTr("Move the sky map by 30 minutes")],
                    ["0", qsTr("Sky map back to now")],
                    ["+ −", qsTr("Zoom the sky map")],
                    ["R", qsTr("Whole sky again")],
                    ["C", qsTr("Constellation lines")],
                    ["L", qsTr("Labels on the sky map")],
                    ["?", qsTr("This help")],
                    ["Q", qsTr("Quit")]
                ]
                Row {
                    spacing: 16
                    Rectangle {
                        width: 56; height: 24
                        radius: Math.min(4, theme.radius)
                        color: "transparent"
                        border.color: ui.line
                        Text {
                            anchors.centerIn: parent
                            text: modelData[0]
                            color: theme.accent
                            font.family: ui.mono
                            font.pixelSize: 11
                        }
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: modelData[1]
                        color: ui.text
                        font.family: ui.sans
                        font.pixelSize: 13
                    }
                }
            }
        }
    }
}
