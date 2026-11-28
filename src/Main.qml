import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 1480
    height: 920
    minimumWidth: 360
    minimumHeight: 420
    visible: true
    title: "Astrographer"
    color: ui.background

    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    property bool helpVisible: false
    property bool showBortle: false // the Bortle card held open, for screenshots
    // Below this the sky map moves under the two panels and the page scrolls:
    // a tiled window, a small screen.
    readonly property bool narrow: width < 1000
    // Narrower still, the two panels stack.
    readonly property bool single: width < 640
    property date now: new Date()

    Timer { interval: 1000; running: true; repeat: true; onTriggered: win.now = new Date() }

    // Sets the view up for a screenshot (see main.cpp): a JSON object of
    // {search, pick, picker, lightMap, zoom: [zoom, x, y], hover: rank, bortle, help}.
    function shoot(json) {
        const a = JSON.parse(json)
        if (a.lightMap) backend.lightMapShown = true
        if (a.picker) picker.open()
        if (a.search) picker.searchFor(a.search, a.pick)
        if (a.zoom) sky.setView(a.zoom[0], a.zoom[1], a.zoom[2])
        if (a.hover) sky.hoverRank(a.hover)
        if (a.bortle) win.showBortle = true
        if (a.help) win.helpVisible = true
    }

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
        function day(ms) { return ms ? locale().toString(siteDate(ms), dateFormat(false)) : "—" }
        // Day and month in the language's own order: "9 Dec", "12月9日".
        function dateFormat(long) {
            const code = translator.language
            if (code === "ja" || code.startsWith("zh")) return long ? "M月d日 dddd" : "M月d日"
            if (code === "ko") return long ? "M월 d일 dddd" : "M월 d일"
            if (code === "hu") return long ? "MMMM d., dddd" : "MMM d."
            return long ? "dddd d MMMM" : "d MMM"
        }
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

        // The place, its Bortle class and the button to change it: beside the
        // wordmark when there is room, on a line of their own when not.
        Component {
            id: placeBar
            RowLayout {
                spacing: 14
                Row {
                    Layout.fillWidth: win.narrow
                    Layout.minimumWidth: 60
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
                        width: win.narrow ? Math.min(implicitWidth, parent.width - 16) : implicitWidth
                        elide: Text.ElideRight
                        text: backend.location.lat === undefined ? qsTr("No location set")
                              : (backend.location.name ? backend.location.name + "   " : "")
                                + ui.latitude(backend.location.lat) + "  " + ui.longitude(backend.location.lon)
                        color: backend.location.lat === undefined ? ui.warn : ui.muted
                        font.family: ui.sans
                        font.pixelSize: 12
                    }
                }
                BortleChip { id: bortle }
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
            }
        }

        // The page scrolls when the window is too small for it.
        Flickable {
            id: page
            anchors.fill: parent
            readonly property real margin: win.narrow ? 16 : 24
            contentWidth: width
            contentHeight: body.height + 2 * margin
            interactive: contentHeight > height + 1
            boundsBehavior: Flickable.StopAtBounds
            clip: true
            ScrollBar.vertical: ScrollBar { policy: page.interactive ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff }

            ColumnLayout {
                id: body
                x: page.margin
                y: page.margin
                width: page.width - 2 * page.margin
                height: win.narrow ? implicitHeight : Math.max(page.height - 2 * page.margin, implicitHeight)
                spacing: win.narrow ? 14 : 18

                // Header: wordmark, place, and the time.
                ColumnLayout {
                    Layout.fillWidth: true
                    z: 2 // the Bortle card opens over the panels
                    spacing: 12

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 20

                        Text {
                            text: "ASTROGRAPHER"
                            color: ui.text
                            font.family: ui.sans
                            font.pixelSize: win.single ? 13 : 15
                            font.weight: Font.Light
                            font.letterSpacing: win.single ? 4 : 7
                        }
                        Rectangle { visible: !win.narrow; width: 1; height: 16; color: ui.line }
                        Loader { active: !win.narrow; visible: active; sourceComponent: placeBar }
                        Item { Layout.fillWidth: true }
                        // Another clock than this computer's: say whose.
                        Text {
                            visible: text.length > 0 && !win.single
                            text: { win.now; return ui.zoneName() }
                            color: theme.accent
                            font.family: ui.sans
                            font.pixelSize: 11
                        }
                        Text {
                            visible: body.width >= 560
                            text: ui.locale().toString(ui.siteDate(win.now.getTime()), ui.dateFormat(true))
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
                    Loader {
                        Layout.fillWidth: true
                        active: win.narrow
                        visible: active
                        sourceComponent: placeBar
                    }
                }

                // Wide: the two panels in a column beside the sky map. Narrow:
                // the panels side by side, or stacked, and the map below.
                GridLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: !win.narrow
                    columns: win.single ? 1 : 2
                    rowSpacing: 16
                    columnSpacing: 16

                    WeatherPanel {
                        Layout.row: 0
                        Layout.column: 0
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.preferredWidth: win.narrow ? 1 : 370
                        Layout.maximumWidth: win.narrow ? Infinity : 370
                        Layout.minimumHeight: 380
                        Layout.preferredHeight: win.narrow ? 400 : 5
                    }
                    MoonPanel {
                        Layout.row: win.narrow && !win.single ? 0 : 1
                        Layout.column: win.narrow && !win.single ? 1 : 0
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.preferredWidth: win.narrow ? 1 : 370
                        Layout.maximumWidth: win.narrow ? Infinity : 370
                        Layout.minimumHeight: 400
                        Layout.preferredHeight: win.narrow ? 400 : 5
                    }
                    SkyMap {
                        id: sky
                        Layout.row: win.narrow ? (win.single ? 2 : 1) : 0
                        Layout.column: win.narrow ? 0 : 1
                        Layout.rowSpan: win.narrow ? 1 : 2
                        Layout.columnSpan: win.narrow && !win.single ? 2 : 1
                        Layout.fillWidth: true
                        Layout.fillHeight: !win.narrow
                        Layout.minimumHeight: 360
                        // Narrow: the disc as wide as the page, with room under it
                        // for the legends.
                        Layout.preferredHeight: win.narrow ? Math.max(360, body.width + 90) : -1
                        wheelScrollsPage: page.interactive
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
                    elide: Text.ElideLeft
                }
            }
        }

        HelpOverlay { anchors.fill: parent; visible: win.helpVisible; onClosed: win.helpVisible = false }
        LocationPicker { id: picker; anchors.fill: parent }
    }
}
