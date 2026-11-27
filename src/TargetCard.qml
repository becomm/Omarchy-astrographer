import QtQuick
import QtQuick.Layouts

// What the ranking knows about one target, shown while its marker on the sky
// map is hovered, with Wikipedia's picture and opening lines when they've
// been fetched.
Rectangle {
    id: card
    property var target: null
    property var info: target ? backend.objectInfo[target.id] : undefined
    readonly property bool hasImage: !!(info && info.image)
    readonly property bool imageOnDisk: !!(info && info.file)
    readonly property color kindColor: target ? ui.kindColor(target.kind) : ui.text

    width: 312
    height: content.implicitHeight + 2
    color: Qt.rgba(0.043, 0.051, 0.071, 0.97)
    border.color: Qt.rgba(kindColor.r, kindColor.g, kindColor.b, 0.45)
    border.width: 1
    radius: theme.radius
    clip: true

    ColumnLayout {
        id: content
        x: 1
        y: 1
        width: parent.width - 2
        spacing: 0

        // The picture, cropped to a band, or a quiet placeholder until it loads.
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 176
            visible: !card.info || card.hasImage
            color: "#07080c"
            Image {
                id: picture
                anchors.fill: parent
                source: card.imageOnDisk ? card.info.file : ""
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
                smooth: true
                opacity: status === Image.Ready ? 1 : 0
                Behavior on opacity { NumberAnimation { duration: 180 } }
            }
            Text {
                anchors.centerIn: parent
                visible: picture.status !== Image.Ready
                text: picture.status === Image.Error ? qsTr("No picture") : qsTr("Loading picture…")
                color: ui.faint
                font.family: ui.sans
                font.pixelSize: 11
            }
            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: 1
                color: ui.line
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.margins: 16
            Layout.topMargin: 14
            spacing: 10

            // Rank, name and designation; type and score.
            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                Text {
                    text: card.target ? "#" + card.target.rank : ""
                    color: card.target && card.target.rank <= 3 ? theme.accent : ui.muted
                    font.family: ui.mono
                    font.pixelSize: 13
                    font.weight: Font.Bold
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    Text {
                        Layout.fillWidth: true
                        text: card.target ? (card.target.name.length ? card.target.name : card.target.id) : ""
                        color: ui.text
                        font.family: ui.sans
                        font.pixelSize: 15
                        font.weight: Font.Medium
                        elide: Text.ElideRight
                    }
                    Row {
                        spacing: 6
                        Rectangle {
                            anchors.verticalCenter: parent.verticalCenter
                            width: 6; height: 6; radius: 3
                            color: card.kindColor
                        }
                        Text {
                            text: card.target ? ui.kindName(card.target.kind)
                                  + (card.target.name.length ? "  ·  " + card.target.id : "") : ""
                            color: ui.muted
                            font.family: ui.sans
                            font.pixelSize: 11
                        }
                    }
                }
                Column {
                    spacing: 4
                    Text {
                        anchors.right: parent.right
                        text: card.target ? Math.round(card.target.score) : ""
                        color: ui.text
                        font.family: ui.mono
                        font.pixelSize: 18
                    }
                    Rectangle {
                        width: 40
                        height: 2
                        radius: Math.min(1, theme.radius)
                        color: ui.line
                        Rectangle {
                            width: parent.width * (card.target ? Math.min(1, card.target.score / 100) : 0)
                            height: parent.height
                            radius: parent.radius
                            color: card.kindColor
                        }
                    }
                }
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 3
                columnSpacing: 10
                rowSpacing: 10
                Stat {
                    Layout.fillWidth: true
                    valueSize: 14
                    label: qsTr("Magnitude")
                    value: card.target ? ui.number(card.target.mag, 1) : ""
                }
                Stat {
                    Layout.fillWidth: true
                    valueSize: 14
                    label: qsTr("Size")
                    value: card.target ? ui.size(card.target.size) : ""
                }
                Stat {
                    Layout.fillWidth: true
                    valueSize: 14
                    label: qsTr("Now")
                    value: card.target ? ui.number(card.target.altitude, 0) + "°" : ""
                    valueColor: card.target && card.target.up ? ui.text : ui.faint
                    detail: card.target ? ui.cardinal(["N", "E", "S", "W"][Math.round(card.target.azimuth / 90) % 4]) : ""
                }
                Stat {
                    Layout.fillWidth: true
                    valueSize: 14
                    label: qsTr("Highest")
                    value: card.target ? ui.number(card.target.maxAltitude, 0) + "°" : ""
                    detail: card.target ? ui.time(card.target.bestTime) : ""
                }
                Stat {
                    Layout.fillWidth: true
                    valueSize: 14
                    label: qsTr("Above 30°")
                    value: card.target ? ui.number(card.target.hoursHigh, 1) : ""
                    detail: "h"
                }
                Stat {
                    Layout.fillWidth: true
                    valueSize: 14
                    label: qsTr("Moon")
                    value: card.target ? ui.number(card.target.moonSeparation, 0) + "°" : ""
                    valueColor: card.target && card.target.moonSeparation < 40 ? ui.warn : ui.text
                }
            }

            Text {
                Layout.fillWidth: true
                visible: text.length > 0
                text: card.info && card.info.extract ? card.info.extract : ""
                color: ui.muted
                font.family: ui.sans
                font.pixelSize: 11
                lineHeight: 1.25
                wrapMode: Text.WordWrap
                maximumLineCount: 5
                elide: Text.ElideRight
            }

            Text {
                Layout.fillWidth: true
                text: card.info && card.info.url ? qsTr("Wikipedia  ·  click the marker to open")
                      : card.info ? "" : qsTr("Looking up Wikipedia…")
                visible: text.length > 0
                color: ui.faint
                font.family: ui.sans
                font.pixelSize: 10
            }
        }
    }
}
