import QtQuick
import QtQuick.Effects
import QtQuick.Layouts

// The world map the observing place is picked on: scroll to zoom, drag to
// move, click to drop the pin, or search for a town. Tiles come from
// OpenStreetMap's own server, which allows this light use from a named app.
Rectangle {
    id: picker
    signal closed()

    // With no place yet there is nothing to go back to, so it can't be
    // dismissed without one.
    readonly property bool required: backend.location.lat === undefined

    property bool hasPin: false
    property real pinLat: 0
    property real pinLon: 0
    property string pinName: ""
    property bool naming: false
    property bool searching: false
    property string lastQuery: ""
    property string searchError: ""
    property var results: []
    property bool pickFirst: false

    visible: false
    color: Qt.rgba(0.02, 0.024, 0.035, 0.82)

    function open() {
        const l = backend.location
        searchInput.text = ""
        results = []
        searchError = ""
        visible = true
        // Laid out first, so the map knows its size before it frames anything.
        Qt.callLater(() => {
            if (l.lat !== undefined) {
                map.centerOn(l.lat, l.lon, 9)
                dropPin(l.lat, l.lon, l.name || "")
            } else {
                map.centerOn(25, 10, map.minZoom)
                hasPin = false
                pinName = ""
            }
            searchInput.forceActiveFocus()
        })
    }

    function close() {
        if (required) return
        visible = false
        closed()
    }

    function accept() {
        if (!hasPin) return
        backend.setLocation(pinLat, pinLon, naming ? "" : pinName)
        visible = false
        closed()
    }

    // A name given comes from the search; otherwise ask OpenStreetMap once
    // the pin has settled, to keep to Nominatim's one request a second.
    function dropPin(lat, lon, name) {
        pinLat = lat
        pinLon = ((lon + 540) % 360) - 180
        hasPin = true
        pinName = name
        naming = name.length === 0
        if (naming) nameTimer.restart()
        else nameTimer.stop()
    }

    function searchFor(query, pick) {
        pickFirst = !!pick
        if (!visible) open()
        Qt.callLater(() => { searchInput.text = query; search() })
    }

    function search() {
        const q = searchInput.text.trim()
        if (!q.length) return
        lastQuery = q
        searching = true
        searchError = ""
        backend.searchPlaces(q)
    }

    function pick(place) {
        results = []
        map.fit(place.south, place.north, place.west, place.east)
        dropPin(place.lat, place.lon, place.name)
        mapArea.forceActiveFocus()
    }

    Timer {
        id: nameTimer
        interval: 600
        onTriggered: backend.lookupPlace(picker.pinLat, picker.pinLon)
    }

    Connections {
        target: backend
        function onPlaceFound(lat, lon, name) {
            if (!picker.naming || lat !== picker.pinLat || lon !== picker.pinLon) return
            picker.pinName = name
            picker.naming = false
        }
        function onPlacesFound(query, places, error) {
            if (query !== picker.lastQuery) return
            picker.searching = false
            picker.results = places
            if (picker.pickFirst && places.length) {
                picker.pickFirst = false
                picker.pick(places[0])
            }
            picker.searchError = error.length ? qsTr("Search failed: %1").arg(error)
                                : places.length ? "" : qsTr("No place found")
        }
    }

    Shortcut { sequence: "Esc"; enabled: picker.visible; onActivated: picker.results.length ? picker.results = [] : picker.close() }
    Shortcut { sequence: "Return"; enabled: picker.visible && !searchInput.activeFocus; onActivated: picker.accept() }
    Shortcut { sequence: "Enter"; enabled: picker.visible && !searchInput.activeFocus; onActivated: picker.accept() }
    Shortcut { sequences: ["+", "="]; enabled: picker.visible && !searchInput.activeFocus; onActivated: map.zoomBy(1) }
    Shortcut { sequence: "-"; enabled: picker.visible && !searchInput.activeFocus; onActivated: map.zoomBy(-1) }
    Shortcut { sequence: "B"; enabled: picker.visible && !searchInput.activeFocus; onActivated: backend.lightMapShown = !backend.lightMapShown }

    // Swallows the dashboard's clicks and hovers; a click outside the panel
    // cancels.
    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.AllButtons
        onClicked: picker.close()
        onWheel: (w) => w.accepted = true
    }

    Rectangle {
        id: panel
        anchors.fill: parent
        anchors.margins: 40
        color: ui.card
        border.color: ui.line
        border.width: 1
        radius: theme.radius
        clip: true

        MouseArea { anchors.fill: parent; hoverEnabled: true }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 1
            spacing: 0

            // Title and how to use it.
            RowLayout {
                Layout.fillWidth: true
                Layout.margins: 18
                Layout.bottomMargin: 14
                spacing: 16
                Text {
                    text: qsTr("Set location").toUpperCase()
                    color: ui.text
                    font.family: ui.sans
                    font.pixelSize: 12
                    font.weight: Font.DemiBold
                    font.letterSpacing: 2.4
                }
                Text {
                    Layout.fillWidth: true
                    text: qsTr("Scroll to zoom   ·   drag to move   ·   click where you observe from")
                    color: ui.muted
                    font.family: ui.sans
                    font.pixelSize: 11
                    elide: Text.ElideRight
                }
                Text {
                    visible: !picker.required
                    text: "✕"
                    color: closeArea.containsMouse ? ui.text : ui.muted
                    font.pixelSize: 15
                    MouseArea {
                        id: closeArea
                        anchors.fill: parent
                        anchors.margins: -8
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: picker.close()
                    }
                }
            }

            // The map.
            Item {
                id: map
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true

                property real zoom: 2
                property real cx: 0.5 // centre, as a fraction of the world's width
                property real cy: 0.5
                readonly property real minZoom: Math.max(0, Math.log2(Math.max(height, 256) / 256))
                readonly property real maxZoom: 18
                readonly property real worldPx: 256 * Math.pow(2, zoom)
                readonly property int level: Math.max(0, Math.min(18, Math.floor(zoom + 0.5)))

                // Web Mercator, the projection the tiles are drawn in.
                function xOf(lon) { return (lon + 180) / 360 }
                function yOf(lat) {
                    const s = Math.sin(Math.max(-85.05, Math.min(85.05, lat)) * Math.PI / 180)
                    return 0.5 - Math.log((1 + s) / (1 - s)) / (4 * Math.PI)
                }
                function lonOf(x) { return (x - Math.floor(x)) * 360 - 180 }
                function latOf(y) { return Math.atan(Math.sinh(Math.PI * (1 - 2 * y))) * 180 / Math.PI }

                // Wraps east and west; stops at the poles.
                function clampView() {
                    cx = cx - Math.floor(cx)
                    const half = height / 2 / worldPx
                    cy = half >= 0.5 ? 0.5 : Math.min(1 - half, Math.max(half, cy))
                }
                function clampZoom(z) { return Math.min(maxZoom, Math.max(minZoom, z)) }
                function centerOn(lat, lon, z) {
                    zoom = clampZoom(z)
                    cx = xOf(lon)
                    cy = yOf(lat)
                    clampView()
                }
                // Zooms keeping the point under (px, py) where it is.
                function zoomAt(px, py, z) {
                    const wx = cx + (px - width / 2) / worldPx, wy = cy + (py - height / 2) / worldPx
                    zoom = clampZoom(z)
                    cx = wx - (px - width / 2) / worldPx
                    cy = wy - (py - height / 2) / worldPx
                    clampView()
                }
                function zoomBy(steps) {
                    if (picker.hasPin && pinItem.onScreen) zoomAt(pinItem.tipX, pinItem.tipY, zoom + steps)
                    else zoomAt(width / 2, height / 2, zoom + steps)
                }
                // Frames a search result's box, close enough to place the pin.
                function fit(south, north, west, east) {
                    const x0 = xOf(west)
                    let x1 = xOf(east)
                    if (x1 < x0) x1 += 1
                    const y0 = yOf(north), y1 = yOf(south)
                    const z = Math.log2(Math.min(width / Math.max(1e-9, (x1 - x0) * 256),
                                                 height / Math.max(1e-9, (y1 - y0) * 256))) - 0.4
                    zoom = clampZoom(Math.min(14, z))
                    cx = (x0 + x1) / 2
                    cy = (y0 + y1) / 2
                    clampView()
                }
                // Where a world point is on screen, taking the nearest copy of
                // a world that wraps.
                function screenX(wx) {
                    let d = wx - cx
                    d -= Math.round(d)
                    return width / 2 + d * worldPx
                }
                function screenY(wy) { return height / 2 + (wy - cy) * worldPx }
                function tileUrl(z, x, y) {
                    return "https://tile.openstreetmap.org/" + z + "/" + x + "/" + y + ".png"
                }

                onHeightChanged: if (zoom < minZoom) zoom = minZoom; else clampView()

                Rectangle { anchors.fill: parent; color: "#0e0f12" }

                // The level below stands in while the sharper tiles load.
                // Toned down to sit in the dark dashboard.
                // The tiles dimmed and greyed to sit in the dark window; with
                // software rendering, which has no shaders, a plain veil.
                Item {
                    anchors.fill: parent
                    readonly property bool shaders: GraphicsInfo.api !== GraphicsInfo.Software
                    layer.enabled: shaders
                    layer.effect: MultiEffect { brightness: -0.18; saturation: -0.45; contrast: -0.05 }
                    TileLayer { map: map; level: map.level - 1; minSize: 360; visible: map.level > 0 }
                    TileLayer { map: map; level: map.level; minSize: 180 }
                    Rectangle { anchors.fill: parent; visible: !parent.shaders; color: Qt.rgba(0.04, 0.05, 0.07, 0.38) }
                }

                // The light pollution atlas over the map, in its zones'
                // colours, clear where the sky is pristine.
                TileLayer {
                    map: map
                    level: map.level
                    minSize: 180
                    provider: "lightpollution"
                    opacity: 0.55
                    visible: backend.lightMapShown && backend.lightMap === "ready"
                }

                MouseArea {
                    id: mapArea
                    anchors.fill: parent
                    hoverEnabled: true
                    focus: true
                    property point pressAt
                    property point last
                    property bool dragged: false
                    cursorShape: dragged ? Qt.ClosedHandCursor : Qt.CrossCursor

                    onPressed: (m) => {
                        forceActiveFocus()
                        picker.results = []
                        pressAt = Qt.point(m.x, m.y)
                        last = pressAt
                        dragged = false
                    }
                    onPositionChanged: (m) => {
                        if (!pressed) return
                        if (!dragged && Math.abs(m.x - pressAt.x) + Math.abs(m.y - pressAt.y) < 5) return
                        dragged = true
                        map.cx -= (m.x - last.x) / map.worldPx
                        map.cy -= (m.y - last.y) / map.worldPx
                        map.clampView()
                        last = Qt.point(m.x, m.y)
                    }
                    onReleased: (m) => {
                        if (!dragged)
                            picker.dropPin(map.latOf(map.cy + (m.y - map.height / 2) / map.worldPx),
                                           map.lonOf(map.cx + (m.x - map.width / 2) / map.worldPx), "")
                        dragged = false
                    }
                    onDoubleClicked: (m) => map.zoomAt(m.x, m.y, map.zoom + 1)
                    onWheel: (w) => {
                        const steps = w.angleDelta.y !== 0 ? w.angleDelta.y / 120 : w.pixelDelta.y / 60
                        map.zoomAt(w.x, w.y, map.zoom + steps * 0.5)
                    }
                }

                // The pin, its tip on the place.
                Canvas {
                    id: pinItem
                    readonly property real tipX: map.screenX(map.xOf(picker.pinLon))
                    readonly property real tipY: map.screenY(map.yOf(picker.pinLat))
                    readonly property bool onScreen: tipX >= 0 && tipX <= map.width && tipY >= 0 && tipY <= map.height
                    visible: picker.hasPin
                    width: 24
                    height: 32
                    x: tipX - width / 2
                    y: tipY - height + 1
                    onPaint: {
                        const c = getContext("2d")
                        c.reset()
                        c.beginPath()
                        c.arc(12, 11, 9.5, Math.PI * 0.78, Math.PI * 0.22, false)
                        c.lineTo(12, 30.5)
                        c.closePath()
                        c.fillStyle = theme.accent
                        c.fill()
                        c.lineWidth = 1.5
                        c.strokeStyle = "#06070a"
                        c.stroke()
                        c.beginPath()
                        c.arc(12, 11, 3.5, 0, Math.PI * 2)
                        c.fillStyle = "#06070a"
                        c.fill()
                    }
                    Connections { target: theme; function onChanged() { pinItem.requestPaint() } }
                }

                // Search, over the map's top-left corner.
                Column {
                    x: 16
                    y: 16
                    width: Math.min(360, map.width - 32)
                    spacing: 6

                    Rectangle {
                        width: parent.width
                        height: 38
                        radius: theme.radius
                        color: Qt.rgba(0.043, 0.051, 0.071, 0.95)
                        border.color: searchInput.activeFocus ? theme.accent : ui.line
                        border.width: 1
                        Text {
                            id: searchIcon
                            anchors.left: parent.left
                            anchors.leftMargin: 12
                            anchors.verticalCenter: parent.verticalCenter
                            text: ""
                            color: ui.muted
                            font.family: ui.mono
                            font.pixelSize: 13
                        }
                        TextInput {
                            id: searchInput
                            anchors.left: searchIcon.right
                            anchors.right: parent.right
                            anchors.leftMargin: 10
                            anchors.rightMargin: 12
                            anchors.verticalCenter: parent.verticalCenter
                            color: ui.text
                            selectionColor: theme.accent
                            selectedTextColor: theme.accentForeground
                            font.family: ui.sans
                            font.pixelSize: 13
                            clip: true
                            onAccepted: picker.search()
                            Keys.onEscapePressed: (e) => {
                                if (picker.results.length) picker.results = []
                                else if (text.length) text = ""
                                else mapArea.forceActiveFocus()
                            }
                            Keys.onDownPressed: if (picker.results.length) picker.pick(picker.results[0])
                            Text {
                                anchors.fill: parent
                                verticalAlignment: Text.AlignVCenter
                                visible: !parent.text.length
                                text: picker.searching ? qsTr("Searching…") : qsTr("Search for a town or a place")
                                color: ui.faint
                                font: parent.font
                            }
                        }
                    }

                    // Matches, or why there are none.
                    Rectangle {
                        width: parent.width
                        visible: picker.results.length > 0 || picker.searchError.length > 0
                        height: resultList.implicitHeight + 8
                        radius: theme.radius
                        color: Qt.rgba(0.043, 0.051, 0.071, 0.97)
                        border.color: ui.line
                        border.width: 1
                        Column {
                            id: resultList
                            x: 4
                            y: 4
                            width: parent.width - 8
                            Text {
                                visible: picker.searchError.length > 0
                                width: parent.width
                                padding: 10
                                text: picker.searchError
                                color: ui.warn
                                font.family: ui.sans
                                font.pixelSize: 12
                            }
                            Repeater {
                                model: picker.results
                                Rectangle {
                                    width: resultList.width
                                    height: 46
                                    radius: Math.min(4, theme.radius)
                                    color: resultArea.containsMouse ? ui.line : "transparent"
                                    Column {
                                        anchors.verticalCenter: parent.verticalCenter
                                        x: 10
                                        width: parent.width - 20
                                        spacing: 2
                                        Text {
                                            width: parent.width
                                            text: modelData.name || modelData.detail
                                            color: ui.text
                                            font.family: ui.sans
                                            font.pixelSize: 13
                                            elide: Text.ElideRight
                                        }
                                        Text {
                                            width: parent.width
                                            text: modelData.detail
                                            color: ui.muted
                                            font.family: ui.sans
                                            font.pixelSize: 10
                                            elide: Text.ElideRight
                                        }
                                    }
                                    MouseArea {
                                        id: resultArea
                                        anchors.fill: parent
                                        hoverEnabled: true
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: picker.pick(modelData)
                                    }
                                }
                            }
                        }
                    }
                }

                // Zoom buttons.
                Column {
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 16
                    spacing: 6
                    Repeater {
                        model: [["+", 1], ["−", -1]]
                        Rectangle {
                            width: 34
                            height: 34
                            radius: theme.radius
                            color: zoomArea.containsMouse ? ui.line : Qt.rgba(0.043, 0.051, 0.071, 0.95)
                            border.color: ui.line
                            border.width: 1
                            Text {
                                anchors.centerIn: parent
                                text: modelData[0]
                                color: ui.text
                                font.family: ui.sans
                                font.pixelSize: 18
                            }
                            MouseArea {
                                id: zoomArea
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: map.zoomBy(modelData[1])
                            }
                        }
                    }
                }

                // The light pollution layer's switch, and its key.
                Column {
                    x: 16
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 16
                    spacing: 6

                    Rectangle {
                        id: lightKey
                        visible: backend.lightMapShown && backend.lightMap === "ready"
                        readonly property int swatch: 16
                        width: keyColumn.implicitWidth + 20
                        height: keyColumn.implicitHeight + 16
                        radius: theme.radius
                        color: Qt.rgba(0.043, 0.051, 0.071, 0.95)
                        border.color: ui.line
                        border.width: 1

                        Column {
                            id: keyColumn
                            x: 10
                            y: 8
                            spacing: 4
                            Row {
                                Repeater {
                                    model: backend.lightZones
                                    // Zone 0 is left clear on the map, so its
                                    // swatch is an outline.
                                    Rectangle {
                                        width: lightKey.swatch
                                        height: 10
                                        color: index === 0 ? "transparent" : modelData.color
                                        opacity: index === 0 ? 1 : 0.85
                                        border.color: index === 0 ? ui.muted : "transparent"
                                        border.width: index === 0 ? 1 : 0
                                    }
                                }
                            }
                            // Each Bortle class under the zones it spans.
                            Item {
                                width: backend.lightZones.length * lightKey.swatch
                                height: classLabel.implicitHeight
                                Repeater {
                                    model: {
                                        const groups = []
                                        backend.lightZones.forEach((z, i) => {
                                            const last = groups[groups.length - 1]
                                            if (last && last.bortle === z.bortle) last.count++
                                            else groups.push({ bortle: z.bortle, first: i, count: 1 })
                                        })
                                        return groups
                                    }
                                    Text {
                                        x: modelData.first * lightKey.swatch
                                        width: modelData.count * lightKey.swatch
                                        horizontalAlignment: Text.AlignHCenter
                                        text: modelData.bortle
                                        color: ui.muted
                                        font.family: ui.mono
                                        font.pixelSize: 10
                                    }
                                }
                                Text { id: classLabel; visible: false; text: "0"; font.family: ui.mono; font.pixelSize: 10 }
                            }
                            Text {
                                text: qsTr("Bortle").toUpperCase()
                                color: ui.faint
                                font.family: ui.sans
                                font.pixelSize: 9
                                font.weight: Font.DemiBold
                                font.letterSpacing: 1.6
                            }
                        }
                    }

                    Rectangle {
                        width: lightRow.implicitWidth + 24
                        height: 34
                        radius: theme.radius
                        color: lightArea.containsMouse ? ui.line : Qt.rgba(0.043, 0.051, 0.071, 0.95)
                        border.color: backend.lightMapShown ? theme.accent : ui.line
                        border.width: 1
                        Row {
                            id: lightRow
                            anchors.centerIn: parent
                            spacing: 8
                            // A switch.
                            Rectangle {
                                anchors.verticalCenter: parent.verticalCenter
                                width: 26; height: 14; radius: 7
                                color: backend.lightMapShown ? theme.accent : "transparent"
                                border.color: backend.lightMapShown ? theme.accent : ui.muted
                                border.width: 1
                                Rectangle {
                                    width: 8; height: 8; radius: 4
                                    anchors.verticalCenter: parent.verticalCenter
                                    x: backend.lightMapShown ? parent.width - width - 3 : 3
                                    color: backend.lightMapShown ? theme.accentForeground : ui.muted
                                    Behavior on x { NumberAnimation { duration: 120 } }
                                }
                            }
                            Text {
                                anchors.verticalCenter: parent.verticalCenter
                                text: !backend.lightMapShown || backend.lightMap === "ready" ? qsTr("Light pollution")
                                      : backend.lightMap === "failed" ? qsTr("Light pollution map unavailable")
                                      : qsTr("Preparing the light pollution map…")
                                color: backend.lightMapShown && backend.lightMap === "failed" ? ui.warn : ui.text
                                font.family: ui.sans
                                font.pixelSize: 12
                            }
                            Text {
                                anchors.verticalCenter: parent.verticalCenter
                                text: "B"
                                color: ui.faint
                                font.family: ui.mono
                                font.pixelSize: 11
                            }
                        }
                        MouseArea {
                            id: lightArea
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: backend.lightMapShown = !backend.lightMapShown
                        }
                    }
                }

                // The tiles' licence asks for this.
                Rectangle {
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    width: credit.implicitWidth + 12
                    height: credit.implicitHeight + 6
                    color: Qt.rgba(0.02, 0.024, 0.035, 0.75)
                    Text {
                        id: credit
                        anchors.centerIn: parent
                        text: "© OpenStreetMap contributors"
                              + (backend.lightMapShown && backend.lightMap === "ready" ? "   ·   Light pollution: D. Lorenz, 2025" : "")
                        color: ui.muted
                        font.family: ui.sans
                        font.pixelSize: 10
                    }
                }

                Rectangle { anchors.top: parent.top; width: parent.width; height: 1; color: ui.line }
                Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: ui.line }
            }

            // The pin's place, and the buttons.
            RowLayout {
                Layout.fillWidth: true
                Layout.margins: 18
                Layout.topMargin: 14
                spacing: 16

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 3
                    Text {
                        Layout.fillWidth: true
                        text: !picker.hasPin ? qsTr("Click the map to place the pin")
                              : picker.naming ? qsTr("Looking up the place…")
                              : picker.pinName.length ? picker.pinName : qsTr("Unnamed place")
                        color: picker.hasPin && !picker.naming ? ui.text : ui.muted
                        font.family: ui.sans
                        font.pixelSize: 15
                        elide: Text.ElideRight
                    }
                    Text {
                        text: picker.hasPin ? ui.number(Math.abs(picker.pinLat), 4) + "° " + ui.cardinal(picker.pinLat >= 0 ? "N" : "S")
                                              + "   " + ui.number(Math.abs(picker.pinLon), 4) + "° " + ui.cardinal(picker.pinLon >= 0 ? "E" : "W")
                                            : qsTr("Weather, Moon and sky are all worked out for this place")
                        color: ui.muted
                        font.family: picker.hasPin ? ui.mono : ui.sans
                        font.pixelSize: 11
                    }
                }

                PickerButton {
                    visible: !picker.required
                    label: qsTr("Cancel")
                    onClicked: picker.close()
                }
                PickerButton {
                    label: qsTr("Use this location")
                    primary: true
                    enabled: picker.hasPin
                    onClicked: picker.accept()
                }
            }
        }
    }

    // One zoom level of tiles. A fixed grid of images, each taking the tile
    // whose column and row fall to it modulo the grid, so a pan changes only
    // the edge that comes into view.
    component TileLayer: Item {
        id: tileLayer
        required property Item map // ids outside an inline component can't be seen from it
        property int level: 0
        property real minSize: 256 // smallest on-screen tile at this layer
        property string provider: "" // an image provider's tiles instead of OpenStreetMap's
        anchors.fill: parent
        readonly property int n: Math.pow(2, Math.max(0, level))
        readonly property real size: tileLayer.map.worldPx / n
        readonly property real viewLeft: tileLayer.map.cx * tileLayer.map.worldPx - tileLayer.map.width / 2
        readonly property real viewTop: tileLayer.map.cy * tileLayer.map.worldPx - tileLayer.map.height / 2
        readonly property int firstX: Math.floor(viewLeft / size)
        readonly property int firstY: Math.floor(viewTop / size)
        readonly property int cols: Math.ceil(tileLayer.map.width / minSize) + 1
        readonly property int rows: Math.ceil(tileLayer.map.height / minSize) + 1

        Repeater {
            model: tileLayer.cols * tileLayer.rows
            Image {
                readonly property int i: index % tileLayer.cols
                readonly property int j: Math.floor(index / tileLayer.cols)
                readonly property int tx: tileLayer.firstX + (((i - tileLayer.firstX) % tileLayer.cols) + tileLayer.cols) % tileLayer.cols
                readonly property int ty: tileLayer.firstY + (((j - tileLayer.firstY) % tileLayer.rows) + tileLayer.rows) % tileLayer.rows
                readonly property bool inside: ty >= 0 && ty < tileLayer.n && tileLayer.level >= 0
                x: Math.floor(tx * tileLayer.size - tileLayer.viewLeft)
                y: Math.floor(ty * tileLayer.size - tileLayer.viewTop)
                width: Math.ceil(tileLayer.size) + 1
                height: Math.ceil(tileLayer.size) + 1
                visible: inside && status === Image.Ready
                readonly property int wrappedX: ((tx % tileLayer.n) + tileLayer.n) % tileLayer.n
                source: !inside || !tileLayer.visible ? ""
                        : tileLayer.provider.length ? "image://" + tileLayer.provider + "/" + tileLayer.level + "/" + wrappedX + "/" + ty
                        : tileLayer.map.tileUrl(tileLayer.level, wrappedX, ty)
                asynchronous: true
                smooth: true
                mipmap: true
            }
        }
    }

    component PickerButton: Rectangle {
        id: button
        property string label
        property bool primary: false
        signal clicked()
        implicitWidth: buttonText.implicitWidth + 36
        implicitHeight: 38
        radius: theme.radius
        opacity: enabled ? 1 : 0.4
        color: primary ? (buttonArea.containsMouse ? Qt.lighter(theme.accent, 1.12) : theme.accent)
                       : (buttonArea.containsMouse ? ui.line : "transparent")
        border.color: primary ? "transparent" : ui.line
        border.width: 1
        Text {
            id: buttonText
            anchors.centerIn: parent
            text: button.label
            color: button.primary ? theme.accentForeground : ui.text
            font.family: ui.sans
            font.pixelSize: 13
            font.weight: button.primary ? Font.DemiBold : Font.Normal
        }
        MouseArea {
            id: buttonArea
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: button.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
            onClicked: if (button.enabled) button.clicked()
        }
    }
}
