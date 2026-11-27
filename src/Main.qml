import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 1480
    height: 920
    minimumWidth: 1180
    minimumHeight: 760
    visible: true
    title: "Astrographer"
    color: ui.background

    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    property bool helpVisible: false
    property date now: new Date()

    Timer { interval: 1000; running: true; repeat: true; onTriggered: win.now = new Date() }

    Shortcut { sequence: "?"; context: Qt.ApplicationShortcut; onActivated: win.helpVisible = !win.helpVisible }
    Shortcut { sequence: "Esc"; context: Qt.ApplicationShortcut; enabled: win.helpVisible; onActivated: win.helpVisible = false }
    Shortcut { sequence: "Q"; context: Qt.ApplicationShortcut; onActivated: Qt.quit() }
    Shortcut { sequence: "Space"; context: Qt.ApplicationShortcut; onActivated: backend.refresh() }
    Shortcut { sequence: "C"; context: Qt.ApplicationShortcut; onActivated: sky.showLines = !sky.showLines }
    Shortcut { sequence: "Left"; context: Qt.ApplicationShortcut; onActivated: backend.shiftSky(-30) }
    Shortcut { sequence: "Right"; context: Qt.ApplicationShortcut; onActivated: backend.shiftSky(30) }
    Shortcut { sequence: "0"; context: Qt.ApplicationShortcut; onActivated: backend.resetSky() }
    Shortcut { sequence: "L"; context: Qt.ApplicationShortcut; onActivated: sky.showLabels = !sky.showLabels }

    // Colours, type and formatting shared by every panel.
    QtObject {
        id: ui
        readonly property color background: "#06070a"
        readonly property color card: "#0b0d12"
        readonly property color line: "#171a22"
        readonly property color text: "#e7e9ef"
        readonly property color muted: "#8b91a3"
        readonly property color faint: "#4d5361"
        readonly property color warn: "#f0a46c"
        readonly property string sans: "Adwaita Sans"
        readonly property string mono: "JetBrainsMono Nerd Font"

        function locale() { translator.language; return Qt.locale() }
        function number(v, digits) { return Number(v).toLocaleString(locale(), 'f', digits) }
        function time(ms) { return ms ? locale().toString(new Date(ms), "HH:mm") : "—" }
        function hour(ms) { return locale().toString(new Date(ms), "HH") }
        function day(ms) { return ms ? locale().toString(new Date(ms), "d MMM") : "—" }
        function hours(h) {
            const m = Math.floor(h * 60) % 1440
            return String(Math.floor(m / 60)).padStart(2, "0") + ":" + String(m % 60).padStart(2, "0")
        }
        function size(arcmin) {
            return arcmin >= 60 ? number(arcmin / 60, 1) + "°" : number(arcmin, arcmin < 10 ? 1 : 0) + "′"
        }
        function latitude(v) { return number(Math.abs(v), 1) + "° " + (v >= 0 ? cardinal("N") : cardinal("S")) }
        function longitude(v) { return number(Math.abs(v), 1) + "° " + (v >= 0 ? cardinal("E") : cardinal("W")) }
        function cardinal(key) {
            switch (key) {
            case "N": return qsTr("N")
            case "E": return qsTr("E")
            case "S": return qsTr("S")
            case "W": return qsTr("W")
            }
            return key
        }
        function darknessName(key) {
            switch (key) {
            case "astronomical": return qsTr("astro dark")
            case "nautical": return qsTr("nautical dark")
            case "civil": return qsTr("twilight only")
            }
            return qsTr("no darkness")
        }
        function kindName(key) {
            switch (key) {
            case "emission": return qsTr("Emission nebula")
            case "reflection": return qsTr("Reflection nebula")
            case "planetary": return qsTr("Planetary nebula")
            case "remnant": return qsTr("Supernova remnant")
            case "galaxy": return qsTr("Galaxy")
            case "globular": return qsTr("Globular cluster")
            case "open": return qsTr("Open cluster")
            }
            return ""
        }
        function kindColor(key) {
            switch (key) {
            case "emission": return "#ff7a93"
            case "reflection": return "#7fa8ff"
            case "planetary": return "#5fe0c8"
            case "remnant": return "#ffa06e"
            case "galaxy": return "#f3d58b"
            case "globular": return "#c9a6ff"
            case "open": return "#9fc9e8"
            }
            return text
        }
        function ratingColor(score) { return score >= 70 ? theme.accent : score >= 50 ? "#e8c67a" : score >= 30 ? warn : "#e0707a" }
    }

    // Right-to-left languages mirror the window; the Translator sets the
    // application's layout direction.
    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 24
            spacing: 18

            // Header: wordmark, place, and the time.
            RowLayout {
                Layout.fillWidth: true
                spacing: 20

                Text {
                    text: "ASTROGRAPHER"
                    color: ui.text
                    font.family: ui.sans
                    font.pixelSize: 15
                    font.weight: Font.Light
                    font.letterSpacing: 7
                }
                Rectangle { width: 1; height: 16; color: ui.line }
                Row {
                    spacing: 10
                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        width: 6; height: 6; radius: 3
                        color: backend.locationError.length ? ui.warn : theme.accent
                        property real pulse: 1
                        opacity: backend.busy ? pulse : 1
                        SequentialAnimation on pulse {
                            running: backend.busy
                            loops: Animation.Infinite
                            NumberAnimation { to: 0.2; duration: 600 }
                            NumberAnimation { to: 1; duration: 600 }
                        }
                    }
                    Text {
                        text: backend.location.lat === undefined ? qsTr("Locating…")
                              : (backend.location.name ? backend.location.name + "   " : "")
                                + ui.latitude(backend.location.lat) + "  " + ui.longitude(backend.location.lon)
                        color: ui.muted
                        font.family: ui.sans
                        font.pixelSize: 12
                    }
                }
                Item { Layout.fillWidth: true }
                Text {
                    text: ui.locale().toString(win.now, "dddd d MMMM")
                    color: ui.muted
                    font.family: ui.sans
                    font.pixelSize: 12
                }
                Text {
                    text: ui.locale().toString(win.now, "HH:mm")
                    color: ui.text
                    font.family: ui.mono
                    font.pixelSize: 15
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 16

                ColumnLayout {
                    Layout.preferredWidth: 370
                    Layout.maximumWidth: 370
                    Layout.fillHeight: true
                    spacing: 16
                    WeatherPanel { Layout.fillWidth: true; Layout.fillHeight: true; Layout.preferredHeight: 5 }
                    MoonPanel { Layout.fillWidth: true; Layout.fillHeight: true; Layout.preferredHeight: 5 }
                }

                SkyMap {
                    id: sky
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                }

                TargetsPanel {
                    Layout.preferredWidth: 420
                    Layout.maximumWidth: 420
                    Layout.fillHeight: true
                }
            }

            Text {
                Layout.fillWidth: true
                text: qsTr("Space refresh   ·   ? shortcuts   ·   Q quit")
                color: ui.faint
                font.family: ui.sans
                font.pixelSize: 10
                font.letterSpacing: 0.5
                horizontalAlignment: Text.AlignRight
            }
        }

        HelpOverlay { anchors.fill: parent; visible: win.helpVisible; onClosed: win.helpVisible = false }
    }
}
