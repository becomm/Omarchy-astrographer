import QtQuick

// The sky right now as a polar chart centred on the visible celestial pole
// (Polaris in the north). The zenith is up, the open circle is everything
// above the horizon, and the darkened rim is the sky below it.
Card {
    id: panel
    title: qsTr("Sky now")
    property var sky: backend.sky
    property bool ready: sky && sky.stars !== undefined
    property bool showLines: true
    property bool showLabels: true
    note: ready ? (sky.live ? qsTr("Now") : qsTr("Tonight at %1").arg(ui.time(sky.time))) + "  ·  "
                  + qsTr("centred on %1").arg(sky.south ? qsTr("the south pole") : "Polaris")
                  + "  ·  " + qsTr("LST %1").arg(ui.hours(sky.siderealTime)) : ""
    noteColor: ready && !sky.live ? theme.accent : ui.muted

    Item {
        id: stage
        anchors.fill: parent
        readonly property real size: Math.min(width, height)
        readonly property real r: size / 2 - 12
        readonly property real cx: width / 2
        readonly property real cy: height / 2
        function sx(p) { return cx + p.x * r }
        function sy(p) { return cy + p.y * r }

        Canvas {
            id: canvas
            anchors.fill: parent
            property var skyData: panel.sky
            property bool lines: panel.showLines
            property color accent: theme.accent
            onSkyDataChanged: requestPaint()
            onLinesChanged: requestPaint()
            onAccentChanged: requestPaint()
            onWidthChanged: requestPaint()
            onHeightChanged: requestPaint()

            onPaint: {
                const ctx = getContext("2d")
                ctx.reset()
                const s = panel.sky
                if (!panel.ready) return
                const cx = stage.cx, cy = stage.cy, r = stage.r
                const X = p => cx + p.x * r, Y = p => cy + p.y * r
                const scale = stage.size / 720

                ctx.save()
                ctx.beginPath(); ctx.arc(cx, cy, r, 0, Math.PI * 2); ctx.clip()

                // Deep blue at the zenith fading to black at the edge.
                const z = s.zenith
                const bg = ctx.createRadialGradient(X(z), Y(z), 0, cx, cy, r * 1.2)
                bg.addColorStop(0, "#0e1424")
                bg.addColorStop(1, "#05060a")
                ctx.fillStyle = bg
                ctx.fillRect(cx - r, cy - r, r * 2, r * 2)

                // Declination rings for scale.
                ctx.strokeStyle = Qt.rgba(0.55, 0.62, 0.8, 0.07)
                ctx.lineWidth = 1
                for (const ring of s.rings) {
                    ctx.beginPath(); ctx.arc(cx, cy, ring * r, 0, Math.PI * 2); ctx.stroke()
                }

                // Constellation figures.
                if (canvas.lines) {
                    ctx.lineWidth = Math.max(0.8, scale)
                    for (const l of s.lines) {
                        ctx.strokeStyle = l.up ? Qt.rgba(0.55, 0.65, 0.9, 0.38) : Qt.rgba(0.55, 0.65, 0.9, 0.08)
                        ctx.beginPath()
                        ctx.moveTo(cx + l.x1 * r, cy + l.y1 * r)
                        ctx.lineTo(cx + l.x2 * r, cy + l.y2 * r)
                        ctx.stroke()
                    }
                }

                // Stars: area falls off with magnitude, the brightest glow.
                for (const st of s.stars) {
                    const radius = Math.max(0.7, (5.0 - st.mag) * 0.75) * scale
                    const x = X(st), y = Y(st)
                    const a = st.up ? 1 : 0.22
                    if (st.mag < 1.6 && st.up) {
                        const g = ctx.createRadialGradient(x, y, 0, x, y, radius * 4)
                        g.addColorStop(0, Qt.rgba(0.85, 0.9, 1, 0.35))
                        g.addColorStop(1, Qt.rgba(0.85, 0.9, 1, 0))
                        ctx.fillStyle = g
                        ctx.beginPath(); ctx.arc(x, y, radius * 4, 0, Math.PI * 2); ctx.fill()
                    }
                    ctx.fillStyle = Qt.rgba(0.94, 0.96, 1, a)
                    ctx.beginPath(); ctx.arc(x, y, radius, 0, Math.PI * 2); ctx.fill()
                }

                // Targets from the list, ringed in their kind's colour.
                for (const t of s.targets) {
                    ctx.strokeStyle = ui.kindColor(t.kind)
                    ctx.globalAlpha = t.up ? 0.9 : 0.25
                    ctx.lineWidth = 1.2
                    ctx.beginPath(); ctx.arc(X(t), Y(t), 6 * Math.max(0.8, scale), 0, Math.PI * 2); ctx.stroke()
                }
                ctx.globalAlpha = 1

                // The Moon.
                const m = s.moon
                if (Math.hypot(m.x, m.y) < 1) {
                    const g = ctx.createRadialGradient(X(m), Y(m), 0, X(m), Y(m), 22 * scale)
                    g.addColorStop(0, Qt.rgba(0.96, 0.94, 0.88, m.up ? 0.35 : 0.08))
                    g.addColorStop(1, Qt.rgba(0.96, 0.94, 0.88, 0))
                    ctx.fillStyle = g
                    ctx.beginPath(); ctx.arc(X(m), Y(m), 22 * scale, 0, Math.PI * 2); ctx.fill()
                    ctx.fillStyle = Qt.rgba(0.96, 0.94, 0.88, m.up ? 1 : 0.3)
                    ctx.beginPath(); ctx.arc(X(m), Y(m), 6 * scale, 0, Math.PI * 2); ctx.fill()
                }

                // Below the horizon: the rim outside the horizon curve.
                ctx.beginPath()
                ctx.arc(cx, cy, r, 0, Math.PI * 2)
                s.horizon.forEach((p, i) => i ? ctx.lineTo(X(p), Y(p)) : ctx.moveTo(X(p), Y(p)))
                ctx.closePath()
                ctx.fillRule = Qt.OddEvenFill
                ctx.fillStyle = Qt.rgba(0.02, 0.02, 0.03, 0.62)
                ctx.fill()

                ctx.strokeStyle = Qt.rgba(canvas.accent.r, canvas.accent.g, canvas.accent.b, 0.55)
                ctx.lineWidth = 1.2
                ctx.beginPath()
                s.horizon.forEach((p, i) => i ? ctx.lineTo(X(p), Y(p)) : ctx.moveTo(X(p), Y(p)))
                ctx.closePath()
                ctx.stroke()

                // Zenith cross and the pole.
                ctx.strokeStyle = Qt.rgba(1, 1, 1, 0.3)
                ctx.lineWidth = 1
                ctx.beginPath()
                ctx.moveTo(X(z) - 5, Y(z)); ctx.lineTo(X(z) + 5, Y(z))
                ctx.moveTo(X(z), Y(z) - 5); ctx.lineTo(X(z), Y(z) + 5)
                ctx.stroke()
                ctx.strokeStyle = Qt.rgba(canvas.accent.r, canvas.accent.g, canvas.accent.b, 0.6)
                ctx.beginPath(); ctx.arc(cx, cy, 9, 0, Math.PI * 2); ctx.stroke()
                ctx.restore()

                // The chart's edge.
                ctx.strokeStyle = Qt.rgba(1, 1, 1, 0.08)
                ctx.beginPath(); ctx.arc(cx, cy, r, 0, Math.PI * 2); ctx.stroke()
            }
        }

        // Text sits on top as real text items, for crisp type and spacing.
        // Labels are placed greedily, brightest stars first, each taking the
        // first nearby spot that doesn't collide with one already placed.
        FontMetrics { id: starFont; font.family: ui.sans; font.pixelSize: 10 }
        FontMetrics { id: groupFont; font.family: ui.sans; font.pixelSize: 9; font.weight: Font.DemiBold }

        property var placedLabels: {
            if (!panel.ready || !panel.showLabels || width <= 0) return []
            const boxes = [], out = []
            const free = b => b.x >= 0 && b.x + b.w <= width && boxes.every(o =>
                b.x >= o.x + o.w || b.x + b.w <= o.x || b.y >= o.y + o.h || b.y + b.h <= o.y)
            const place = (text, px, py, w, h, offsets, style, up) => {
                for (const [dx, dy] of offsets) {
                    const box = { x: px + dx(w), y: py + dy(h), w: w, h: h }
                    if (free(box)) { boxes.push(box); out.push({ text: text, x: box.x, y: box.y, style: style, up: up }); return }
                }
            }
            // Reserve the targets' numbers and the Moon first.
            for (const t of panel.sky.targets) boxes.push({ x: sx(t) - 7, y: sy(t) - 16, w: 22, h: 24 })
            boxes.push({ x: sx(panel.sky.moon) - 8, y: sy(panel.sky.moon) - 8, w: 16, h: 16 })

            const stars = panel.sky.stars.filter(st => st.name.length && st.up && (st.mag < 1.6 || st.name === "Polaris"))
                                          .sort((a, b) => a.mag - b.mag)
            for (const st of stars) {
                const w = starFont.advanceWidth(st.name) + 2, h = 13
                place(st.name, sx(st), sy(st), w, h,
                      [[w => 7, h => -h / 2], [w => -w - 7, h => -h / 2], [w => -w / 2, h => -h - 5], [w => -w / 2, h => 5]],
                      "star", true)
            }
            for (const l of panel.sky.labels) {
                if (Math.hypot(l.x, l.y) > 0.97) continue
                const text = l.name.toUpperCase()
                const w = groupFont.advanceWidth(text) + text.length * 2, h = 12
                place(text, sx(l), sy(l), w, h,
                      [[w => -w / 2, h => 10], [w => -w / 2, h => -h - 10], [w => -w / 2, h => -h / 2],
                       [w => 10, h => -h / 2], [w => -w - 10, h => -h / 2], [w => -w / 2, h => 24], [w => -w / 2, h => -h - 24]],
                      "group", l.up)
            }
            return out
        }

        Repeater {
            model: stage.placedLabels
            Text {
                x: modelData.x
                y: modelData.y
                text: modelData.text
                color: modelData.style === "star" ? Qt.rgba(0.9, 0.92, 1, 0.75)
                     : Qt.rgba(0.6, 0.68, 0.88, modelData.up ? 0.6 : 0.18)
                font.family: ui.sans
                font.pixelSize: modelData.style === "star" ? 10 : 9
                font.weight: modelData.style === "star" ? Font.Normal : Font.DemiBold
                font.letterSpacing: modelData.style === "star" ? 0 : 2
            }
        }
        Repeater {
            model: panel.ready ? panel.sky.targets : []
            Text {
                x: stage.sx(modelData) + 7
                y: stage.sy(modelData) - height - 2
                text: modelData.rank
                color: ui.kindColor(modelData.kind)
                opacity: modelData.up ? 1 : 0.35
                font.family: ui.mono
                font.pixelSize: 10
                font.weight: Font.Bold
            }
        }
        Repeater {
            model: panel.ready ? panel.sky.cardinals : []
            Text {
                x: stage.sx(modelData) - width / 2
                y: stage.sy(modelData) - height / 2
                visible: Math.hypot(modelData.x, modelData.y) < 0.98
                text: ui.cardinal(modelData.key)
                color: theme.accent
                font.family: ui.mono
                font.pixelSize: 11
                font.weight: Font.Bold
            }
        }
        Text {
            visible: !panel.ready
            anchors.centerIn: parent
            text: backend.locationError.length ? backend.locationError : qsTr("Locating…")
            width: parent.width * 0.7
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
            color: backend.locationError.length ? ui.warn : ui.muted
            font.family: ui.sans
            font.pixelSize: 13
        }

        // Legend, bottom left.
        Column {
            anchors.left: parent.left
            anchors.bottom: parent.bottom
            spacing: 5
            visible: panel.ready
            Repeater {
                model: [
                    { swatch: "horizon", label: qsTr("Horizon") },
                    { swatch: "moon", label: qsTr("Moon") },
                    { swatch: "target", label: qsTr("Top targets, numbered") }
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
        Text {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            visible: panel.ready
            text: qsTr("C lines · L labels")
            color: ui.faint
            font.family: ui.sans
            font.pixelSize: 10
        }
    }
}
