import QtQuick

// The Moon's pass across tonight's sky, azimuth along and altitude up. The
// dashed arc is the celestial equator: how high it climbs is set by the
// latitude alone, and the Moon rides above or below it by its declination,
// which swings ±28° through the month because its orbit is tilted 5° to the
// ecliptic, itself tilted 23.4° to the equator.
Item {
    id: arc
    property var moon: ({})
    property real latitude: 0
    readonly property real horizonY: height - 16
    readonly property real topMargin: 6
    function px(p) { return p.x * width }
    function py(p) { return horizonY - (horizonY - topMargin) * Math.max(-0.05, p.y) }
    readonly property real centreAz: latitude >= 0 ? 180 : 0
    function azX(az) { return ((az - centreAz + 540) % 360) / 360 * width }

    Canvas {
        id: canvas
        anchors.fill: parent
        property var moonData: arc.moon
        onMoonDataChanged: requestPaint()
        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()

        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            const m = arc.moon
            if (!m || !m.path) return

            // Altitude guides every 30°.
            ctx.strokeStyle = Qt.rgba(1, 1, 1, 0.04)
            ctx.lineWidth = 1
            for (let a = 30; a < 90; a += 30) {
                const y = arc.py({y: a / 90})
                ctx.beginPath(); ctx.moveTo(0, y); ctx.lineTo(width, y); ctx.stroke()
            }

            // Celestial equator, dashed.
            ctx.setLineDash([2, 4])
            ctx.strokeStyle = Qt.rgba(0.6, 0.65, 0.78, 0.35)
            ctx.beginPath()
            m.equator.forEach((p, i) => i ? ctx.lineTo(arc.px(p), arc.py(p)) : ctx.moveTo(arc.px(p), arc.py(p)))
            ctx.stroke()
            ctx.setLineDash([])

            // The Moon's own path, fading in from the horizon.
            const grad = ctx.createLinearGradient(0, arc.horizonY, 0, arc.topMargin)
            grad.addColorStop(0, Qt.rgba(0.95, 0.93, 0.86, 0.25))
            grad.addColorStop(1, Qt.rgba(0.95, 0.93, 0.86, 0.9))
            ctx.strokeStyle = grad
            ctx.lineWidth = 1.6
            ctx.beginPath()
            let last = null
            for (const p of m.path) {
                const x = arc.px(p), y = arc.py(p)
                // The path can cross due north (or south) and wrap the chart.
                if (last === null || Math.abs(x - last) > width / 2) ctx.moveTo(x, y); else ctx.lineTo(x, y)
                last = x
            }
            ctx.stroke()

            // Horizon.
            ctx.strokeStyle = Qt.rgba(1, 1, 1, 0.16)
            ctx.beginPath(); ctx.moveTo(0, arc.horizonY); ctx.lineTo(width, arc.horizonY); ctx.stroke()

            // The culmination, marked with a fine drop line.
            let peak = m.path[0]
            for (const p of m.path) if (p.y > peak.y) peak = p
            ctx.setLineDash([1, 3])
            ctx.strokeStyle = Qt.rgba(0.95, 0.93, 0.86, 0.3)
            ctx.beginPath(); ctx.moveTo(arc.px(peak), arc.py(peak)); ctx.lineTo(arc.px(peak), arc.horizonY); ctx.stroke()
            ctx.setLineDash([])

            // Where it is now.
            if (m.now.y > -0.05) {
                const x = arc.px(m.now), y = arc.py(m.now)
                const glow = ctx.createRadialGradient(x, y, 0, x, y, 10)
                glow.addColorStop(0, Qt.rgba(0.95, 0.93, 0.86, 0.5))
                glow.addColorStop(1, Qt.rgba(0.95, 0.93, 0.86, 0))
                ctx.fillStyle = glow
                ctx.beginPath(); ctx.arc(x, y, 10, 0, Math.PI * 2); ctx.fill()
                ctx.fillStyle = "#f4f1e8"
                ctx.beginPath(); ctx.arc(x, y, 3.5, 0, Math.PI * 2); ctx.fill()
            }
        }
    }

    Repeater {
        model: [{ key: "E", az: 90 }, { key: "S", az: 180 }, { key: "W", az: 270 }, { key: "N", az: 0 }]
        Text {
            x: arc.azX(modelData.az) - width / 2
            y: arc.horizonY + 3
            visible: x > 2 && x + width < arc.width - 2
            text: ui.cardinal(modelData.key)
            color: ui.faint
            font.family: ui.mono
            font.pixelSize: 9
        }
    }
}
