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

    // No place yet: nothing can be worked out, so ask for one first.
    Component.onCompleted: if (backend.location.lat === undefined) picker.open()

    Shortcut { sequence: "?"; context: Qt.ApplicationShortcut; enabled: !picker.visible; onActivated: win.helpVisible = !win.helpVisible }
    Shortcut { sequence: "Esc"; context: Qt.ApplicationShortcut; enabled: win.helpVisible && !picker.visible; onActivated: win.helpVisible = false }
    Shortcut { sequence: "Q"; context: Qt.ApplicationShortcut; onActivated: Qt.quit() }
    Shortcut { sequence: "Space"; context: Qt.ApplicationShortcut; enabled: !picker.visible; onActivated: backend.refresh() }
    Shortcut { sequence: "C"; context: Qt.ApplicationShortcut; enabled: !picker.visible; onActivated: sky.showLines = !sky.showLines }
    Shortcut { sequence: "Left"; context: Qt.ApplicationShortcut; enabled: !picker.visible; onActivated: backend.shiftSky(-30) }
    Shortcut { sequence: "Right"; context: Qt.ApplicationShortcut; enabled: !picker.visible; onActivated: backend.shiftSky(30) }
    Shortcut { sequence: "0"; context: Qt.ApplicationShortcut; enabled: !picker.visible; onActivated: backend.resetSky() }
    Shortcut { sequence: "S"; context: Qt.ApplicationShortcut; enabled: !picker.visible; onActivated: picker.open() }
    Shortcut { sequences: ["+", "="]; context: Qt.ApplicationShortcut; enabled: !picker.visible; onActivated: sky.zoomBy(1.6) }
    Shortcut { sequence: "-"; context: Qt.ApplicationShortcut; enabled: !picker.visible; onActivated: sky.zoomBy(1 / 1.6) }
    Shortcut { sequence: "R"; context: Qt.ApplicationShortcut; enabled: !picker.visible; onActivated: sky.resetView() }
    Shortcut { sequence: "L"; context: Qt.ApplicationShortcut; enabled: !picker.visible; onActivated: sky.showLabels = !sky.showLabels }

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
        // Times are the clock at the observing place, not this computer's:
        // a Date shifted so its local fields read the place's time.
        function siteDate(ms) {
            backend.timeZone
            const d = new Date(ms)
            return new Date(ms + backend.utcOffset(ms) * 1000 + d.getTimezoneOffset() * 60000)
        }
        function time(ms) { return ms ? locale().toString(siteDate(ms), "HH:mm") : "—" }
        function hour(ms) { return locale().toString(siteDate(ms), "HH") }
        function day(ms) { return ms ? locale().toString(siteDate(ms), "d MMM") : "—" }
        // "Santiago time" when the place keeps another clock than this computer.
        function zoneName() {
            backend.timeZone
            if (!backend.timeZone.length || backend.sameTimeAsHere()) return ""
            const offset = backend.utcOffset(Date.now()) / 60
            const sign = offset < 0 ? "−" : "+"
            const h = Math.floor(Math.abs(offset) / 60), m = Math.abs(offset) % 60
            return qsTr("%1 time").arg(backend.timeZone.split("/").pop().replace(/_/g, " "))
                + "  UTC" + sign + h + (m ? ":" + String(m).padStart(2, "0") : "")
        }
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
                        anchors.verticalCenter: parent.verticalCenter
                        text: backend.location.lat === undefined ? qsTr("No location set")
                              : (backend.location.name ? backend.location.name + "   " : "")
                                + ui.latitude(backend.location.lat) + "  " + ui.longitude(backend.location.lon)
                        color: backend.location.lat === undefined ? ui.warn : ui.muted
                        font.family: ui.sans
                        font.pixelSize: 12
                    }
                }
                // Opens the world map to pick the place on.
                Rectangle {
                    implicitWidth: setLabel.implicitWidth + 24
                    implicitHeight: 26
                    radius: theme.radius
                    color: setArea.containsMouse ? Qt.alpha(theme.accent, 0.12) : "transparent"
                    border.color: Qt.alpha(theme.accent, setArea.containsMouse ? 0.8 : 0.45)
                    border.width: 1
                    Text {
                        id: setLabel
                        anchors.centerIn: parent
                        text: qsTr("Set location").toUpperCase()
                        color: theme.accent
                        font.family: ui.sans
                        font.pixelSize: 10
                        font.weight: Font.DemiBold
                        font.letterSpacing: 1.6
                    }
                    MouseArea {
                        id: setArea
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: picker.open()
                    }
                }
                Item { Layout.fillWidth: true }
                // Another clock than this computer's: say whose.
                Text {
                    visible: text.length > 0
                    text: { win.now; return ui.zoneName() }
                    color: theme.accent
                    font.family: ui.sans
                    font.pixelSize: 11
                }
                Text {
                    text: ui.locale().toString(ui.siteDate(win.now.getTime()), "dddd d MMMM")
                    color: ui.muted
                    font.family: ui.sans
                    font.pixelSize: 12
                }
                Text {
                    text: ui.locale().toString(ui.siteDate(win.now.getTime()), "HH:mm")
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
        LocationPicker { id: picker; anchors.fill: parent }
    }
}
