import QtQuick

// The Moon as it looks tonight: the lit part bounded by the limb and an
// elliptical terminator, the rest in faint earthshine. Seen from the south
// the whole face turns upside down.
Canvas {
    id: disc
    property real illumination: 0.5
    property bool waxing: true
    property bool southern: false

    onIlluminationChanged: requestPaint()
    onWaxingChanged: requestPaint()
    onSouthernChanged: requestPaint()
    onWidthChanged: requestPaint()

    // Rough places of the large maria on the near side, in units of the
    // radius with north up, so the face is recognisable rather than a ball.
    readonly property var maria: [
        [-0.36, -0.36, 0.27], [0.12, -0.40, 0.17], [0.27, -0.10, 0.20], [0.63, -0.27, 0.12],
        [0.52, 0.14, 0.14], [-0.15, 0.42, 0.15], [-0.60, -0.02, 0.30], [0.30, 0.28, 0.10],
        [-0.42, 0.20, 0.16], [-0.05, -0.62, 0.10]
    ]

    onPaint: {
        const ctx = getContext("2d")
        const r = Math.min(width, height) / 2 - 6
        const cx = width / 2, cy = height / 2
        ctx.reset()
        ctx.save()
        ctx.translate(cx, cy)
        if (southern) ctx.rotate(Math.PI)

        // A soft halo, brighter as more of the face is lit.
        const halo = ctx.createRadialGradient(0, 0, r * 0.9, 0, 0, r + 6)
        halo.addColorStop(0, Qt.rgba(0.95, 0.93, 0.86, 0.10 * illumination))
        halo.addColorStop(1, Qt.rgba(0.95, 0.93, 0.86, 0))
        ctx.fillStyle = halo
        ctx.beginPath(); ctx.arc(0, 0, r + 6, 0, Math.PI * 2); ctx.fill()

        function face(light) {
            const g = ctx.createRadialGradient(-r * 0.3, -r * 0.3, r * 0.1, 0, 0, r)
            g.addColorStop(0, light ? "#f4f1e8" : "#1c1e24")
            g.addColorStop(1, light ? "#b9b4a6" : "#121318")
            ctx.fillStyle = g
            ctx.beginPath(); ctx.arc(0, 0, r, 0, Math.PI * 2); ctx.fill()
            // Each mare fades out at its edge, as the real ones do.
            for (const m of maria) {
                const x = m[0] * r, y = m[1] * r, mr = m[2] * r
                const g2 = ctx.createRadialGradient(x, y, 0, x, y, mr)
                const c = light ? [0.42, 0.41, 0.38, 0.38] : [0, 0, 0, 0.22]
                g2.addColorStop(0, Qt.rgba(c[0], c[1], c[2], c[3]))
                g2.addColorStop(0.7, Qt.rgba(c[0], c[1], c[2], c[3] * 0.7))
                g2.addColorStop(1, Qt.rgba(c[0], c[1], c[2], 0))
                ctx.fillStyle = g2
                ctx.beginPath(); ctx.arc(x, y, mr, 0, Math.PI * 2); ctx.fill()
            }
        }

        face(false)

        // Limb on the lit side, then the terminator back: an ellipse whose
        // width runs from the limb (new) through a line (quarter) to the far
        // limb (full).
        const side = waxing ? 1 : -1
        const k = Math.max(0, Math.min(1, illumination))
        ctx.beginPath()
        for (let i = 0; i <= 60; ++i) {
            const t = -Math.PI / 2 + Math.PI * i / 60
            const px = side * r * Math.cos(t), py = r * Math.sin(t)
            if (i === 0) ctx.moveTo(px, py); else ctx.lineTo(px, py)
        }
        for (let i = 60; i >= 0; --i) {
            const t = -Math.PI / 2 + Math.PI * i / 60
            ctx.lineTo(side * r * Math.cos(t) * (1 - 2 * k), r * Math.sin(t))
        }
        ctx.closePath()
        ctx.save()
        ctx.clip()
        face(true)
        ctx.restore()

        ctx.strokeStyle = Qt.rgba(1, 1, 1, 0.06)
        ctx.lineWidth = 1
        ctx.beginPath(); ctx.arc(0, 0, r, 0, Math.PI * 2); ctx.stroke()
        ctx.restore()
    }
}
