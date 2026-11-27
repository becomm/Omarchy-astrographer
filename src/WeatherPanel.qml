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
            : backend.location.lat === undefined ? qsTr("Locating…") : qsTr("Fetching the forecast…")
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

        // Hour by hour: clear-sky bars, and below them cloud by height.
        Item {
            id: chart
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 120
            property var hours: panel.ready ? panel.weather.hours : []
            property real slot: hours.length ? width / hours.length : 0
            property real stripsHeight: 3 * 9 + 2 * 3
            property real barsHeight: height - stripsHeight - 30

            Repeater {
                model: chart.hours
                Item {
                    x: index * chart.slot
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
                        model: ["low", "mid", "high"]
                        Rectangle {
                            anchors.horizontalCenter: parent.horizontalCenter
                            y: chart.barsHeight + 10 + index * 12
                            width: Math.max(3, chart.slot - 2)
                            height: 9
                            radius: Math.min(1, theme.radius)
                            color: Qt.rgba(0.78, 0.82, 0.92, 0.05 + 0.75 * hour[modelData] / 100)
                        }
                    }
                    Text {
                        visible: index % 2 === 0
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: chart.height - 14
                        text: ui.hour(hour.time)
                        color: ui.faint
                        font.family: ui.mono
                        font.pixelSize: 9
                    }
                }
            }
            // Row labels for the cloud strips, tucked to the left edge.
            Repeater {
                model: [qsTr("Low"), qsTr("Mid"), qsTr("High")]
                Text {
                    x: -panel.padding + 4
                    y: chart.barsHeight + 10 + index * 12
                    height: 9
                    verticalAlignment: Text.AlignVCenter
                    text: modelData.charAt(0)
                    color: ui.faint
                    font.family: ui.mono
                    font.pixelSize: 8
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
