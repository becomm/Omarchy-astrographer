import QtQuick
import QtQuick.Layouts

// Tonight's forecast reduced to what matters for imaging: one clear-sky
// score, the hours behind it, and cloud split by height.
Card {
    id: panel
    title: qsTr("Tonight")
    property var weather: backend.weather
    property var night: backend.night
    property bool ready: weather && weather.valid === true
    note: night && night.valid ? ui.time(night.dusk) + " → " + ui.time(night.dawn) + "  " + ui.darknessName(night.darkness) : ""

    function ratingName(key) {
        switch (key) {
        case "excellent": return qsTr("Excellent")
        case "good": return qsTr("Good")
        case "fair": return qsTr("Fair")
        case "poor": return qsTr("Poor")
        case "cloudy": return qsTr("Clouded out")
        }
        return ""
    }

    Text {
        visible: !panel.ready
        anchors.centerIn: parent
        width: parent.width
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
        text: backend.weatherError.length ? backend.weatherError
            : backend.location.lat === undefined ? qsTr("No location set") : qsTr("Fetching the forecast…")
        color: backend.weatherError.length ? ui.warn : ui.muted
        font.family: ui.sans
        font.pixelSize: 13
    }

    ColumnLayout {
        visible: panel.ready
        anchors.fill: parent
        spacing: 16

        // The headline: a 0–100 clear-sky index and its verdict.
        RowLayout {
            Layout.fillWidth: true
            spacing: 18
            Row {
                spacing: 4
                Text {
                    id: score
                    text: panel.ready ? Math.round(panel.weather.score) : ""
                    color: ui.text
                    font.family: ui.sans
                    font.pixelSize: 64
                    font.weight: Font.Light
                    lineHeight: 0.85
                }
                Text {
                    anchors.baseline: score.baseline
                    text: "/100"
                    color: ui.faint
                    font.family: ui.mono
                    font.pixelSize: 12
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 5
                Text {
                    text: qsTr("Clear sky").toUpperCase()
                    color: ui.faint
                    font.family: ui.sans
                    font.pixelSize: 9
                    font.weight: Font.DemiBold
                    font.letterSpacing: 1.8
                }
                Text {
                    text: panel.ready ? panel.ratingName(panel.weather.rating) : ""
                    color: ui.ratingColor(panel.ready ? panel.weather.score : 0)
                    font.family: ui.sans
                    font.pixelSize: 22
                    font.weight: Font.Medium
                }
                Text {
                    visible: panel.ready
                    text: panel.ready ? qsTr("Best %1 – %2").arg(ui.time(panel.weather.bestFrom)).arg(ui.time(panel.weather.bestTo)) : ""
                    color: ui.muted
                    font.family: ui.mono
                    font.pixelSize: 11
                }
            }
        }

        // Twenty ticks: the index at a glance.
        Row {
            Layout.fillWidth: true
            spacing: 3
            Repeater {
                model: 20
                Rectangle {
                    width: (panel.width - 2 * panel.padding - 19 * 3) / 20
                    height: 4
                    radius: Math.min(2, theme.radius)
                    color: panel.ready && index < Math.round(panel.weather.score / 5)
                           ? ui.ratingColor(panel.weather.score) : ui.line
                }
            }
        }

        // Hour by hour: clear-sky bars, and below them cloud by height, high
        // cloud on top and low cloud at the bottom, as they sit in the sky.
        Item {
            id: chart
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 130
            property var hours: panel.ready ? panel.weather.hours : []
            readonly property var layers: [{ key: "high", name: qsTr("High") },
                                           { key: "mid", name: qsTr("Mid") },
                                           { key: "low", name: qsTr("Low") }]
            readonly property real gutter: 46
            readonly property real stripHeight: 10
            readonly property real stripGap: 4
            property real slot: hours.length ? (width - gutter) / hours.length : 0
            property real stripsHeight: 3 * stripHeight + 2 * stripGap
            property real barsHeight: height - stripsHeight - 32
            function stripY(i) { return barsHeight + 10 + i * (stripHeight + stripGap) }

            Repeater {
                model: chart.hours
                Item {
                    x: chart.gutter + index * chart.slot
                    width: chart.slot
                    height: chart.height
                    property var hour: modelData
                    opacity: hour.dark ? 1 : 0.45

                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: chart.barsHeight - height
                        width: Math.max(3, chart.slot - 5)
                        height: Math.max(2, chart.barsHeight * hour.score / 100)
                        radius: Math.min(2, theme.radius)
                        color: ui.ratingColor(hour.score)
                        opacity: 0.85
                    }
                    Repeater {
                        model: chart.layers
                        Rectangle {
                            anchors.horizontalCenter: parent.horizontalCenter
                            y: chart.stripY(index)
                            width: Math.max(3, chart.slot - 2)
                            height: chart.stripHeight
                            radius: Math.min(1, theme.radius)
                            color: Qt.rgba(0.78, 0.82, 0.92, 0.06 + 0.8 * hour[modelData.key] / 100)
                        }
                    }
                    Text {
                        visible: index % 2 === 0
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: chart.height - 15
                        text: ui.hour(hour.time)
                        color: ui.muted
                        font.family: ui.mono
                        font.pixelSize: 10
                    }
                }
            }
            // Row labels for the cloud strips, in the left gutter.
            Repeater {
                model: chart.layers
                Text {
                    x: 0
                    y: chart.stripY(index)
                    width: chart.gutter - 6
                    height: chart.stripHeight
                    verticalAlignment: Text.AlignVCenter
                    text: modelData.name
                    elide: Text.ElideRight
                    color: ui.muted
                    font.family: ui.sans
                    font.pixelSize: 10
                    font.weight: Font.Medium
                }
            }
        }

        GridLayout {
            Layout.fillWidth: true
            columns: 4
            columnSpacing: 10
            Stat {
                Layout.fillWidth: true
                label: qsTr("Coldest")
                value: panel.ready ? ui.number(panel.weather.minTemperature, 0) + "°" : ""
            }
            Stat {
                Layout.fillWidth: true
                label: qsTr("Humidity")
                value: panel.ready ? ui.number(panel.weather.humidity, 0) + "%" : ""
            }
            Stat {
                Layout.fillWidth: true
                label: qsTr("Wind")
                value: panel.ready ? ui.number(panel.weather.wind, 0) : ""
                detail: "km/h"
            }
            Stat {
                Layout.fillWidth: true
                label: qsTr("Dew")
                value: panel.ready ? (panel.weather.dewRisk ? qsTr("Risk") : qsTr("Unlikely")) : ""
                valueColor: panel.ready && panel.weather.dewRisk ? ui.warn : ui.text
            }
        }
    }
}
