import QtQuick
import QtQuick.Layouts

// The Moon tonight: its face, when it rises, peaks and sets, and the arc it
// draws across the sky from here.
Card {
    id: panel
    title: qsTr("Moon")
    property var moon: backend.moon
    property bool ready: moon && moon.path !== undefined
    note: ready ? ui.number(moon.distance, 0) + " km" : ""

    function phaseName(key) {
        switch (key) {
        case "new": return qsTr("New Moon")
        case "waxingCrescent": return qsTr("Waxing Crescent")
        case "firstQuarter": return qsTr("First Quarter")
        case "waxingGibbous": return qsTr("Waxing Gibbous")
        case "full": return qsTr("Full Moon")
        case "waningGibbous": return qsTr("Waning Gibbous")
        case "lastQuarter": return qsTr("Last Quarter")
        case "waningCrescent": return qsTr("Waning Crescent")
        }
        return ""
    }
    function signed(v) { return (v >= 0 ? "+" : "−") + ui.number(Math.abs(v), 1) + "°" }

    ColumnLayout {
        visible: panel.ready
        anchors.fill: parent
        spacing: 14

        RowLayout {
            Layout.fillWidth: true
            spacing: 18
            MoonDisc {
                Layout.preferredWidth: 92
                Layout.preferredHeight: 92
                illumination: panel.ready ? panel.moon.illumination : 0
                waxing: panel.ready ? panel.moon.waxing : true
                southern: panel.ready && panel.moon.latitude < 0
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4
                Text {
                    text: panel.ready ? panel.phaseName(panel.moon.phase) : ""
                    color: ui.text
                    font.family: ui.sans
                    font.pixelSize: 20
                    font.weight: Font.Medium
                }
                Text {
                    text: panel.ready ? qsTr("%1% lit · %2 days").arg(ui.number(panel.moon.illumination * 100, 0))
                                                                 .arg(ui.number(panel.moon.age, 1)) : ""
                    color: ui.muted
                    font.family: ui.mono
                    font.pixelSize: 11
                }
                Text {
                    text: panel.ready ? (panel.moon.up
                        ? qsTr("Up now · alt %1° · az %2°").arg(ui.number(panel.moon.altitude, 0)).arg(ui.number(panel.moon.azimuth, 0))
                        : qsTr("Below the horizon")) : ""
                    color: ui.muted
                    font.family: ui.mono
                    font.pixelSize: 11
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Stat {
                Layout.fillWidth: true
                label: qsTr("Rise")
                value: panel.ready ? ui.time(panel.moon.rise) : ""
            }
            Stat {
                Layout.fillWidth: true
                label: qsTr("Culmination")
                value: panel.ready ? ui.time(panel.moon.transit) : ""
                detail: panel.ready ? ui.number(panel.moon.transitAltitude, 0) + "°" : ""
            }
            Stat {
                Layout.fillWidth: true
                label: qsTr("Set")
                value: panel.ready ? ui.time(panel.moon.set) : ""
            }
        }

        MoonArc {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 70
            moon: panel.moon
            latitude: panel.ready ? panel.moon.latitude : 0
        }

        Text {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: panel.ready ? qsTr("Lat %1 · Dec %2 · Orbit %3 of ±5.1°")
                                    .arg(ui.latitude(panel.moon.latitude))
                                    .arg(panel.signed(panel.moon.declination))
                                    .arg(panel.signed(panel.moon.eclipticLatitude)) : ""
            color: ui.faint
            font.family: ui.mono
            font.pixelSize: 10
        }

        Rectangle { Layout.fillWidth: true; height: 1; color: ui.line }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Repeater {
                model: panel.ready ? panel.moon.phases.filter(p => p.key === "full" || p.key === "new") : []
                Stat {
                    Layout.fillWidth: true
                    label: modelData.key === "full" ? qsTr("Next full") : qsTr("Next new")
                    value: ui.day(modelData.time)
                    valueSize: 12
                }
            }
            Stat {
                Layout.fillWidth: true
                label: qsTr("Apogee")
                value: panel.ready ? ui.day(panel.moon.apogee) : ""
                valueSize: 12
            }
            Stat {
                Layout.fillWidth: true
                label: qsTr("Perigee")
                value: panel.ready ? ui.day(panel.moon.perigee) : ""
                valueSize: 12
            }
        }
    }
}
