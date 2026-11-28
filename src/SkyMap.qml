import QtQuick

// The sky above: the zenith in the middle, the horizon as the edge of the
// disc, north up and east to the left, as seen lying on your back with your
// head to the north. Scroll to zoom and drag to move; fainter stars, names
// and the rest of the catalog fade in as you zoom, so the whole sky stays
// quiet.
Card {
    id: panel
    title: qsTr("Sky now")
    property var sky: backend.sky
    property bool ready: sky && sky.stars !== undefined
    property bool showLines: true
    property bool showLabels: true
    // Inside a page that scrolls, the wheel scrolls it and Ctrl + wheel zooms.
    property bool wheelScrollsPage: false
    note: ready ? (sky.live ? qsTr("Now") : qsTr("Tonight at %1").arg(ui.time(sky.time))) + "  ·  "
                  + qsTr("zenith at the centre") + "  ·  " + qsTr("LST %1").arg(ui.hours(sky.siderealTime)) : ""
    noteColor: ready && !sky.live ? theme.accent : ui.muted

    function resetView() { stage.hovered = null; stage.zoom = 1; stage.vx = 0; stage.vy = 0 }
    function setView(zoom, x, y) { stage.hovered = null; stage.zoom = zoom; stage.vx = x; stage.vy = y; stage.clampView() }
    function hoverRank(rank) { stage.hovered = sky.targets.find(t => t.rank === rank && t.up) || null }
    function zoomBy(factor) { stage.hovered = null; stage.zoomAt(stage.width / 2, stage.height / 2, stage.zoom * factor) }

    Item {
        id: stage
        // The disc takes the whole card, the title and legends sitting in
        // its corners.
        anchors.fill: parent
        anchors.margins: 8 - panel.padding
        anchors.topMargin: 8 - panel.padding - 26
        z: -1

        // The view: how far zoomed in, and the chart point at the middle.
        property real zoom: 1
        property real vx: 0
        property real vy: 0
        readonly property real maxZoom: 12
        readonly property real base: Math.max(10, Math.min(width, height) / 2 - 22) // room for N and S
        readonly property real k: base * zoom // pixels per chart unit
        readonly property real cx: width / 2
        readonly property real cy: height / 2
        readonly property real level: Math.log2(zoom) // 0 out, 1 at ×2, 2 at ×4…
        function sx(p) { return cx + (p.x - vx) * k }
        function sy(p) { return cy + (p.y - vy) * k }

        // Zoomed in, the middle can go anywhere the disc still fills it.
        function clampView() {
            const limit = Math.max(0, 1 - 1 / zoom)
            const d = Math.hypot(vx, vy)
            if (d > limit) { vx *= limit / d; vy *= limit / d }
        }
        // Keeps the chart point under (px, py) where it is.
        function zoomAt(px, py, z) {
            const ux = vx + (px - cx) / k, uy = vy + (py - cy) / k
            zoom = Math.max(1, Math.min(maxZoom, z))
            vx = ux - (px - cx) / k
            vy = uy - (py - cy) / k
            clampView()
        }

        Canvas {
            id: canvas
            anchors.fill: parent
            renderTarget: Canvas.FramebufferObject
            renderStrategy: Canvas.Cooperative
            property var skyData: panel.sky
            property bool lines: panel.showLines
            property bool labels: panel.showLabels
            property color accent: theme.accent
            onSkyDataChanged: requestPaint()
            onLinesChanged: requestPaint()
            onLabelsChanged: requestPaint()
            onAccentChanged: requestPaint()
            Connections {
                target: stage
                function onZoomChanged() { canvas.requestPaint() }
                function onVxChanged() { canvas.requestPaint() }
                function onVyChanged() { canvas.requestPaint() }
            }
            onWidthChanged: requestPaint()
            onHeightChanged: requestPaint()

            function fade(v, from, to) { return Math.max(0, Math.min(1, (v - from) / (to - from))) }
            function spaced(text) { return text.toUpperCase().split("").join(" ") }

            onPaint: {
                const ctx = getContext("2d")
                ctx.reset()
                if (!panel.ready) return
                const s = panel.sky
                const k = stage.k, L = stage.level, W = width, H = height
                const ox = stage.cx - stage.vx * k, oy = stage.cy - stage.vy * k // zenith on screen
                const X = p => stage.cx + (p.x - stage.vx) * k
                const Y = p => stage.cy + (p.y - stage.vy) * k
                const onScreen = (x, y, m) => x > -m && x < W + m && y > -m && y < H + m
                const unit = Math.min(1.25, stage.base / 420) // grows with the panel, not the zoom

                ctx.save()
                ctx.beginPath(); ctx.arc(ox, oy, k, 0, Math.PI * 2); ctx.clip()

                // Deep blue overhead fading to black at the horizon.
                const bg = ctx.createRadialGradient(ox, oy, 0, ox, oy, k)
                bg.addColorStop(0, "#0f1628")
                bg.addColorStop(1, "#06070b")
                ctx.fillStyle = bg
                ctx.fillRect(0, 0, W, H)

                // Altitude rings at 30° and 60°, and the meridian, once zoomed.
                const grid = fade(L, 0.4, 1.2)
                if (grid > 0) {
                    ctx.strokeStyle = Qt.rgba(0.55, 0.62, 0.8, 0.10 * grid)
                    ctx.lineWidth = 1
                    for (const alt of [30, 60]) {
                        ctx.beginPath(); ctx.arc(ox, oy, Math.tan((90 - alt) * Math.PI / 360) * k, 0, Math.PI * 2); ctx.stroke()
                    }
                    ctx.beginPath()
                    ctx.moveTo(ox, oy - k); ctx.lineTo(ox, oy + k)
                    ctx.moveTo(ox - k, oy); ctx.lineTo(ox + k, oy)
                    ctx.stroke()
                }

                // Constellation figures, faint until zoomed.
                if (canvas.lines) {
                    ctx.strokeStyle = Qt.rgba(0.55, 0.65, 0.9, 0.16 + 0.2 * fade(L, 0, 1.5))
                    ctx.lineWidth = Math.max(0.8, unit)
                    ctx.beginPath()
                    for (const l of s.lines) {
                        const x1 = stage.cx + (l.x1 - stage.vx) * k, y1 = stage.cy + (l.y1 - stage.vy) * k
                        const x2 = stage.cx + (l.x2 - stage.vx) * k, y2 = stage.cy + (l.y2 - stage.vy) * k
                        if (Math.max(x1, x2) < 0 || Math.min(x1, x2) > W || Math.max(y1, y2) < 0 || Math.min(y1, y2) > H) continue
                        ctx.moveTo(x1, y1); ctx.lineTo(x2, y2)
                    }
                    ctx.stroke()
                }

                // The rest of the catalog, small and quiet, from ×2.
                const others = fade(L, 0.8, 1.6)
                if (others > 0) {
                    ctx.lineWidth = 1
                    for (const o of s.objects) {
                        const x = X(o), y = Y(o)
                        if (!onScreen(x, y, 30)) continue
                        // Apparent size near the zenith: a degree is about k/115.
                        const r = Math.max(2.2, Math.min(28, o.size / 60 * k / 115 / 2))
                        ctx.strokeStyle = ui.kindColor(o.kind)
                        ctx.globalAlpha = 0.45 * others
                        ctx.beginPath(); ctx.arc(x, y, r, 0, Math.PI * 2); ctx.stroke()
                    }
                    ctx.globalAlpha = 1
                }

                // Stars: fainter ones come in with the zoom; the brightest glow.
                const limit = 3.4 + 1.1 * L
                const grow = 1 + 0.18 * L
                for (const st of s.stars) {
                    const a = fade(limit + 0.6 - st.mag, 0, 0.6)
                    if (a <= 0) continue
                    const x = X(st), y = Y(st)
                    if (!onScreen(x, y, 10)) continue
                    const radius = Math.max(0.7, (5.2 - st.mag) * 0.7) * unit * grow
                    if (st.mag < 1.3) {
                        const g = ctx.createRadialGradient(x, y, 0, x, y, radius * 4)
                        g.addColorStop(0, Qt.rgba(0.85, 0.9, 1, 0.3))
                        g.addColorStop(1, Qt.rgba(0.85, 0.9, 1, 0))
                        ctx.fillStyle = g
                        ctx.beginPath(); ctx.arc(x, y, radius * 4, 0, Math.PI * 2); ctx.fill()
                    }
                    ctx.fillStyle = Qt.rgba(0.94, 0.96, 1, a)
                    ctx.beginPath(); ctx.arc(x, y, radius, 0, Math.PI * 2); ctx.fill()
                }

                // The Moon.
                const m = s.moon
                if (m.up) {
                    const mr = 6 * unit * Math.min(3, grow), mx = X(m), my = Y(m)
                    const g = ctx.createRadialGradient(mx, my, 0, mx, my, mr * 4)
                    g.addColorStop(0, Qt.rgba(0.96, 0.94, 0.88, 0.35))
                    g.addColorStop(1, Qt.rgba(0.96, 0.94, 0.88, 0))
                    ctx.fillStyle = g
                    ctx.beginPath(); ctx.arc(mx, my, mr * 4, 0, Math.PI * 2); ctx.fill()
                    ctx.fillStyle = "#f4f1e8"
                    ctx.beginPath(); ctx.arc(mx, my, mr, 0, Math.PI * 2); ctx.fill()
                }

                // Tonight's targets, ringed in their kind's colour.
                const ring = 6 * Math.max(0.85, unit)
                for (const t of s.targets) {
                    if (!t.up) continue
                    ctx.strokeStyle = ui.kindColor(t.kind)
                    ctx.lineWidth = 1.4
                    ctx.beginPath(); ctx.arc(X(t), Y(t), ring, 0, Math.PI * 2); ctx.stroke()
                }

                // Labels, placed greedily so none overlap: the targets' numbers
                // first, then star names, constellations and the catalog, each
                // tier fading in at its zoom.
                const boxes = []
                const free = b => b.x >= 0 && b.x + b.w <= W && b.y >= 0 && b.y + b.h <= H && boxes.every(o =>
                    b.x >= o.x + o.w || b.x + b.w <= o.x || b.y >= o.y + o.h || b.y + b.h <= o.y)
                const place = (px, py, w, h, offsets) => {
                    for (const [dx, dy] of offsets) {
                        const b = { x: px + dx(w), y: py + dy(h), w: w, h: h }
                        if (free(b)) { boxes.push(b); return b }
                    }
                    return null
                }
                const beside = [[w => ring + 2, h => -h - 1], [w => -w - ring - 2, h => -h - 1],
                                [w => ring + 2, h => 1], [w => -w - ring - 2, h => 1],
                                [w => -w / 2, h => -h - ring - 2], [w => -w / 2, h => ring + 2]]

                // Every marker's own spot is taken before any text goes down.
                const up = s.targets.filter(t => t.up)
                for (const t of up) boxes.push({ x: X(t) - ring, y: Y(t) - ring, w: ring * 2, h: ring * 2 })
                if (m.up) boxes.push({ x: X(m) - 8, y: Y(m) - 8, w: 16, h: 16 })

                ctx.textBaseline = "top"
                ctx.font = "bold 11px 'JetBrainsMono Nerd Font'"
                for (const t of up) {
                    const text = String(t.rank)
                    const b = place(X(t), Y(t), ctx.measureText(text).width + 2, 12, beside)
                    if (!b) continue
                    ctx.fillStyle = ui.kindColor(t.kind)
                    ctx.fillText(text, b.x + 1, b.y)
                }

                if (canvas.labels) {
                    ctx.font = "10px 'Adwaita Sans'"
                    const nameLimit = 0.6 + 1.5 * L
                    const named = s.stars.filter(st => st.name.length && st.mag < nameLimit + 0.4)
                                         .sort((a, b) => a.mag - b.mag)
                    for (const st of named) {
                        const x = X(st), y = Y(st)
                        if (!onScreen(x, y, 0)) continue
                        const w = ctx.measureText(st.name).width + 2
                        const b = place(x, y, w, 12, [[w => 7, h => -h / 2], [w => -w - 7, h => -h / 2],
                                                      [w => -w / 2, h => -h - 5], [w => -w / 2, h => 5]])
                        if (!b) continue
                        ctx.fillStyle = Qt.rgba(0.9, 0.92, 1, 0.78 * fade(nameLimit + 0.4 - st.mag, 0, 0.4))
                        ctx.fillText(st.name, b.x + 1, b.y)
                    }

                    const groups = fade(L, 0.35, 1.0)
                    if (groups > 0) {
                        ctx.font = "bold 9px 'Adwaita Sans'"
                        ctx.fillStyle = Qt.rgba(0.6, 0.68, 0.88, 0.55 * groups)
                        for (const l of s.labels) {
                            const x = X(l), y = Y(l)
                            if (!onScreen(x, y, 0) || Math.hypot(l.x, l.y) > 0.97) continue
                            const text = spaced(l.name)
                            const w = ctx.measureText(text).width
                            const b = place(x, y, w, 11, [[w => -w / 2, h => -h / 2], [w => -w / 2, h => 10],
                                                          [w => -w / 2, h => -h - 10]])
                            if (b) ctx.fillText(text, b.x, b.y)
                        }
                    }

                    const ids = fade(L, 1.6, 2.3)
                    if (ids > 0) {
                        ctx.font = "9px 'Adwaita Sans'"
                        const brightFirst = s.objects.filter(o => onScreen(X(o), Y(o), 0)).sort((a, b) => a.mag - b.mag)
                        for (const o of brightFirst) {
                            const text = o.name.length && L > 2.5 ? o.id + " " + o.name : o.id
                            const w = ctx.measureText(text).width + 2
                            const b = place(X(o), Y(o), w, 11, [[w => 5, h => -h / 2], [w => -w - 5, h => -h / 2]])
                            if (!b) continue
                            ctx.fillStyle = ui.kindColor(o.kind)
                            ctx.globalAlpha = 0.6 * ids
                            ctx.fillText(text, b.x + 1, b.y)
                        }
                        ctx.globalAlpha = 1
                    }
                }
                ctx.restore()

                // The horizon, and the compass points just outside it.
                ctx.strokeStyle = Qt.rgba(canvas.accent.r, canvas.accent.g, canvas.accent.b, 0.55)
                ctx.lineWidth = 1.2
                ctx.beginPath(); ctx.arc(ox, oy, k, 0, Math.PI * 2); ctx.stroke()
                ctx.font = "bold 11px 'JetBrainsMono Nerd Font'"
                ctx.textBaseline = "middle"
                ctx.textAlign = "center"
                ctx.fillStyle = canvas.accent
                for (const [key, dx, dy] of [["N", 0, -1], ["S", 0, 1], ["E", -1, 0], ["W", 1, 0]]) {
                    const x = ox + dx * (k + 11), y = oy + dy * (k + 11)
                    if (onScreen(x, y, -4)) ctx.fillText(ui.cardinal(key), x, y)
                }
            }
        }

        // Zoomed in, the sky runs under the title and the legends: shade
        // those strips so the text stays readable.
        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            height: 64
            opacity: Math.min(1, (stage.zoom - 1) * 4)
            visible: opacity > 0
            gradient: Gradient {
                GradientStop { position: 0; color: ui.card }
                GradientStop { position: 0.55; color: Qt.rgba(0.043, 0.051, 0.071, 0.85) }
                GradientStop { position: 1; color: "transparent" }
            }
        }
        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: 110
            opacity: Math.min(1, (stage.zoom - 1) * 4)
            visible: opacity > 0
            gradient: Gradient {
                GradientStop { position: 0; color: "transparent" }
                GradientStop { position: 0.45; color: Qt.rgba(0.043, 0.051, 0.071, 0.85) }
                GradientStop { position: 1; color: ui.card }
            }
        }

        // Hovering a target's marker shows its card; clicking opens its
        // Wikipedia page.
        property var hovered: null
        readonly property real hitRadius: 14
        function targetAt(px, py) {
            if (!panel.ready) return null
            let best = null, bestDistance = hitRadius
            for (const t of panel.sky.targets) {
                if (!t.up) continue
                const d = Math.hypot(sx(t) - px, sy(t) - py)
                if (d < bestDistance) { best = t; bestDistance = d }
            }
            return best
        }
        // Follow the markers as the sky moves under a resting pointer.
        Connections {
            target: panel
            function onSkyChanged() {
                if (!stage.hovered) return
                stage.hovered = panel.sky.targets.find(t => t.id === stage.hovered.id && t.up) || null
            }
        }

        MouseArea {
            id: pointer
            anchors.fill: parent
            hoverEnabled: true
            preventStealing: true // a drag moves the sky, not the page
            property point last
            property point pressAt
            property bool dragged: false
            cursorShape: dragged ? Qt.ClosedHandCursor : stage.hovered ? Qt.PointingHandCursor
                         : stage.zoom > 1 ? Qt.OpenHandCursor : Qt.ArrowCursor
            onPressed: mouse => {
                pressAt = Qt.point(mouse.x, mouse.y)
                last = pressAt
                dragged = false
            }
            onPositionChanged: mouse => {
                if (pressed) {
                    if (!dragged && Math.hypot(mouse.x - pressAt.x, mouse.y - pressAt.y) < 4) return
                    dragged = true
                    stage.hovered = null
                    stage.vx -= (mouse.x - last.x) / stage.k
                    stage.vy -= (mouse.y - last.y) / stage.k
                    stage.clampView()
                    last = Qt.point(mouse.x, mouse.y)
                    return
                }
                const t = stage.targetAt(mouse.x, mouse.y)
                if (!t) stage.hovered = null
                else if (!stage.hovered || stage.hovered.id !== t.id) stage.hovered = t
            }
            onReleased: dragged = false
            onExited: stage.hovered = null
            onClicked: {
                if (dragged) return
                const info = stage.hovered ? backend.objectInfo[stage.hovered.id] : null
                if (info && info.url) Qt.openUrlExternally(info.url)
            }
            onDoubleClicked: mouse => { if (!stage.hovered) stage.zoomAt(mouse.x, mouse.y, stage.zoom * 2) }
            onWheel: wheel => {
                if (panel.wheelScrollsPage && !(wheel.modifiers & Qt.ControlModifier)) {
                    wheel.accepted = false
                    return
                }
                const steps = wheel.angleDelta.y !== 0 ? wheel.angleDelta.y / 120 : wheel.pixelDelta.y / 60
                stage.hovered = null
                stage.zoomAt(wheel.x, wheel.y, stage.zoom * Math.pow(1.25, steps))
            }
        }

        // A halo on the hovered marker.
        Rectangle {
            visible: stage.hovered !== null
            readonly property color tint: stage.hovered ? ui.kindColor(stage.hovered.kind) : "transparent"
            width: 28; height: 28; radius: 14
            x: stage.hovered ? stage.sx(stage.hovered) - width / 2 : 0
            y: stage.hovered ? stage.sy(stage.hovered) - height / 2 : 0
            color: Qt.rgba(tint.r, tint.g, tint.b, 0.14)
            border.color: tint
            border.width: 1.5
        }

        TargetCard {
            z: 10
            visible: stage.hovered !== null
            target: stage.hovered
            // Beside the marker, on whichever side has room, kept on the stage.
            readonly property real mx: stage.hovered ? stage.sx(stage.hovered) : 0
            readonly property real my: stage.hovered ? stage.sy(stage.hovered) : 0
            x: mx + 24 + width <= stage.width ? mx + 24 : Math.max(0, mx - 24 - width)
            // Clear of the title line and the legends.
            y: Math.max(44, Math.min(stage.height - height - 60, my - height / 2))
        }
    }

    Text {
        visible: !panel.ready
        anchors.centerIn: parent
        text: backend.locationError.length ? backend.locationError : qsTr("No location set")
        width: parent.width * 0.7
        wrapMode: Text.WordWrap
        horizontalAlignment: Text.AlignHCenter
        color: backend.locationError.length ? ui.warn : ui.muted
        font.family: ui.sans
        font.pixelSize: 13
    }

    // Legend, bottom left.
    Column {
        id: legend
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        spacing: 5
        visible: panel.ready
        Repeater {
            model: [
                { swatch: "horizon", label: qsTr("Horizon") },
                { swatch: "moon", label: qsTr("Moon") },
                { swatch: "target", label: panel.ready
                    ? qsTr("Top %1 targets · %2 above the horizon · hover for details")
                          .arg(panel.sky.targets.length).arg(panel.sky.targets.filter(t => t.up).length)
                    : "" }
            ]
            Row {
                spacing: 8
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 10; height: modelData.swatch === "horizon" ? 2 : 10
                    radius: modelData.swatch === "horizon" ? 0 : 5
                    color: modelData.swatch === "horizon" ? theme.accent : modelData.swatch === "moon" ? "#f4f1e8" : "transparent"
                    border.width: modelData.swatch === "target" ? 1.2 : 0
                    border.color: ui.kindColor("emission")
                }
                Text { text: modelData.label; color: ui.faint; font.family: ui.sans; font.pixelSize: 10 }
            }
        }
    }

    // Zoom controls and the catalog, bottom right; in a narrow card only
    // the buttons, so nothing runs into the legend.
    Column {
        id: info
        readonly property bool roomy: legend.implicitWidth + 24 + Math.max(catalogNote.implicitWidth, hint.implicitWidth) <= parent.width
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        visible: panel.ready
        spacing: 5
        Row {
            anchors.right: parent.right
            spacing: 6
            Repeater {
                model: [["−", 1 / 1.6], ["+", 1.6]]
                Rectangle {
                    width: 26; height: 26
                    radius: Math.min(13, theme.radius)
                    color: zoomButton.containsMouse ? ui.line : "transparent"
                    border.color: ui.line
                    Text { anchors.centerIn: parent; text: modelData[0]; color: ui.muted; font.family: ui.sans; font.pixelSize: 15 }
                    MouseArea {
                        id: zoomButton
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: panel.zoomBy(modelData[1])
                    }
                }
            }
            Rectangle {
                visible: stage.zoom > 1.01
                width: resetText.implicitWidth + 18; height: 26
                radius: Math.min(13, theme.radius)
                color: resetButton.containsMouse ? ui.line : "transparent"
                border.color: ui.line
                Text {
                    id: resetText
                    anchors.centerIn: parent
                    text: qsTr("×%1 · whole sky").arg(ui.number(stage.zoom, 1))
                    color: ui.muted
                    font.family: ui.sans
                    font.pixelSize: 10
                }
                MouseArea {
                    id: resetButton
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: panel.resetView()
                }
            }
        }
        Text {
            id: catalogNote
            visible: info.roomy
            anchors.right: parent.right
            text: !panel.ready ? ""
                  : panel.sky.fullCatalog ? qsTr("Whole sky · %1 deep-sky objects (OpenNGC)").arg(panel.sky.catalogSize)
                  : qsTr("Built-in catalog · fetching the whole sky…")
            color: panel.ready && !panel.sky.fullCatalog ? ui.warn : ui.faint
            font.family: ui.sans
            font.pixelSize: 10
        }
        Text {
            id: hint
            visible: info.roomy && !panel.wheelScrollsPage
            anchors.right: parent.right
            text: qsTr("Scroll to zoom · drag to move · C lines · L labels")
            color: ui.faint
            font.family: ui.sans
            font.pixelSize: 10
        }
    }
}
