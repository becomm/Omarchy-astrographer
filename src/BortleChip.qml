import QtQuick

// The place's light pollution beside its name: the Bortle class, with the
// atlas zone's own colour. Hovering opens what it rests on.
Item {
    id: chip
    readonly property var lp: backend.skyBrightness
    readonly property bool known: lp.bortle !== undefined
    visible: backend.location.lat !== undefined && (known || lp.pending === true || lp.missing === true)
    implicitWidth: row.implicitWidth + 20
    implicitHeight: 22

    Rectangle {
        anchors.fill: parent
        radius: theme.radius
        color: area.containsMouse ? Qt.alpha(ui.text, 0.06) : "transparent"
        border.color: ui.line
        border.width: 1
    }

    Row {
        id: row
        anchors.centerIn: parent
        spacing: 7
        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: 8; height: 8; radius: 4
            visible: chip.known
            color: chip.known ? chip.lp.color : "transparent"
            border.color: Qt.alpha(ui.text, 0.35)
            border.width: 1
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("Bortle").toUpperCase()
            color: ui.faint
            font.family: ui.sans
            font.pixelSize: 9
            font.weight: Font.DemiBold
            font.letterSpacing: 1.6
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: chip.known ? chip.lp.bortle : chip.lp.pending ? "…" : "—"
            color: chip.known ? ui.text : ui.faint
            font.family: ui.mono
            font.pixelSize: 13
        }
    }

    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
    }

    Rectangle {
        visible: area.containsMouse || win.showBortle
        y: chip.height + 8
        // Left-aligned under the chip, or right-aligned when that would
        // leave the window.
        x: { win.width; visible; return chip.mapToItem(null, 0, 0).x + width > win.width - 12 ? chip.width - width : 0 }
        width: Math.min(300, win.width - 24)
        height: details.implicitHeight + 28
        color: ui.card
        border.color: ui.line
        border.width: 1
        radius: theme.radius

        Column {
            id: details
            x: 14; y: 14
            width: parent.width - 28
            spacing: 8

            Text {
                width: parent.width
                text: chip.known ? qsTr("Bortle %1 · light pollution zone %2").arg(chip.lp.bortle).arg(chip.lp.zone)
                      : chip.lp.pending ? qsTr("Reading the light pollution atlas…")
                      : qsTr("Outside the light pollution atlas (75° N to 65° S)")
                color: ui.text
                font.family: ui.sans
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
            Text {
                visible: chip.known
                width: parent.width
                text: !chip.known ? "" : chip.lp.brightest > 0
                      ? qsTr("Zenith %1 – %2 mag/arcsec²").arg(ui.number(chip.lp.darkest, 2)).arg(ui.number(chip.lp.brightest, 2))
                      : qsTr("Zenith brighter than %1 mag/arcsec²").arg(ui.number(chip.lp.darkest, 2))
                color: ui.muted
                font.family: ui.mono
                font.pixelSize: 11
            }
            Text {
                width: parent.width
                text: qsTr("Estimated from the artificial sky brightness straight up, not observed across the whole sky. World Atlas 2025, David Lorenz, from VIIRS data.")
                color: ui.faint
                font.family: ui.sans
                font.pixelSize: 10
                wrapMode: Text.WordWrap
            }
        }
    }
}
