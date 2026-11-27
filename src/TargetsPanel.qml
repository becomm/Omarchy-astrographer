import QtQuick
import QtQuick.Layouts

// The ten deep-sky objects most worth imaging tonight from here: big and
// bright beats faint and tiny, nebulae and galaxies beat clusters, and an
// object high for hours beats one skimming the horizon.
Card {
    id: panel
    title: qsTr("Top 10 targets")
    note: qsTr("size · brightness · type · altitude")
    property var targets: backend.targets

    Text {
        visible: panel.targets.length === 0
        anchors.centerIn: parent
        text: backend.location.lat === undefined ? qsTr("Locating…") : qsTr("Nothing climbs high enough tonight.")
        color: ui.muted
        font.family: ui.sans
        font.pixelSize: 13
    }

    Column {
        id: list
        anchors.fill: parent
        spacing: 0
        readonly property real rowHeight: Math.max(64, height / 10)

        Repeater {
            model: panel.targets
            Item {
                width: list.width
                height: list.rowHeight
                property var t: modelData

                Rectangle {
                    visible: index > 0
                    width: parent.width
                    height: 1
                    color: ui.line
                }

                Text {
                    id: rank
                    anchors.verticalCenter: parent.verticalCenter
                    width: 26
                    text: String(t.rank).padStart(2, "0")
                    color: index < 3 ? theme.accent : ui.faint
                    font.family: ui.mono
                    font.pixelSize: 12
                }

                Column {
                    anchors.left: rank.right
                    anchors.right: scoreBox.left
                    anchors.rightMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 3

                    Row {
                        spacing: 8
                        width: parent.width
                        Text {
                            id: nameText
                            text: t.name.length ? t.name : t.id
                            color: ui.text
                            font.family: ui.sans
                            font.pixelSize: 14
                            font.weight: Font.Medium
                            elide: Text.ElideRight
                            width: Math.min(implicitWidth, parent.width - idText.implicitWidth - 8)
                        }
                        Text {
                            id: idText
                            anchors.baseline: nameText.baseline
                            text: t.name.length ? t.id : ""
                            color: ui.faint
                            font.family: ui.mono
                            font.pixelSize: 10
                        }
                    }
                    Row {
                        spacing: 6
                        Rectangle {
                            anchors.verticalCenter: parent.verticalCenter
                            width: 6; height: 6; radius: 3
                            color: ui.kindColor(t.kind)
                        }
                        Text {
                            text: ui.kindName(t.kind)
                            color: ui.muted
                            font.family: ui.sans
                            font.pixelSize: 11
                        }
                    }
                    Text {
                        width: parent.width
                        elide: Text.ElideRight
                        text: qsTr("mag %1").arg(ui.number(t.mag, 1)) + "   " + ui.size(t.size)
                              + "   " + qsTr("↑%1° at %2").arg(ui.number(t.maxAltitude, 0)).arg(ui.time(t.bestTime))
                              + "   " + qsTr("%1 h above 30°").arg(ui.number(t.hoursHigh, 1))
                        color: ui.faint
                        font.family: ui.mono
                        font.pixelSize: 10
                    }
                }

                Column {
                    id: scoreBox
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    width: 44
                    spacing: 5
                    Text {
                        anchors.right: parent.right
                        text: Math.round(t.score)
                        color: ui.text
                        font.family: ui.mono
                        font.pixelSize: 15
                    }
                    Rectangle {
                        width: parent.width
                        height: 2
                        radius: Math.min(1, theme.radius)
                        color: ui.line
                        Rectangle {
                            width: parent.width * Math.min(1, t.score / 100)
                            height: parent.height
                            radius: parent.radius
                            color: ui.kindColor(t.kind)
                        }
                    }
                }
            }
        }
    }
}
