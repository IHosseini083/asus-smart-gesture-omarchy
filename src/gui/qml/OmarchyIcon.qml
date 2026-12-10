import QtQuick

Canvas {
    id: root
    property string name: ""
    property color color: theme.foreground
    property real strokeWidth: 1.75

    implicitWidth: 16
    implicitHeight: 16
    antialiasing: true
    renderStrategy: Canvas.Cooperative

    onNameChanged: requestPaint()
    onColorChanged: requestPaint()
    onStrokeWidthChanged: requestPaint()
    onWidthChanged: requestPaint()
    onHeightChanged: requestPaint()

    onPaint: {
        var ctx = getContext("2d")
        ctx.reset()
        if (width <= 0 || height <= 0 || name === "") return

        var sx = width / 24.0
        var sy = height / 24.0
        ctx.scale(sx, sy)
        ctx.strokeStyle = root.color.toString()
        ctx.fillStyle = root.color.toString()
        ctx.lineWidth = root.strokeWidth
        ctx.lineCap = "round"
        ctx.lineJoin = "round"

        function rrect(x, y, w, h, r) {
            ctx.beginPath()
            ctx.moveTo(x + r, y)
            ctx.lineTo(x + w - r, y)
            ctx.quadraticCurveTo(x + w, y, x + w, y + r)
            ctx.lineTo(x + w, y + h - r)
            ctx.quadraticCurveTo(x + w, y + h, x + w - r, y + h)
            ctx.lineTo(x + r, y + h)
            ctx.quadraticCurveTo(x, y + h, x, y + h - r)
            ctx.lineTo(x, y + r)
            ctx.quadraticCurveTo(x, y, x + r, y)
            ctx.closePath()
        }

        if (name === "gestures") {
            // Touchpad outline with active left edge bar
            rrect(2.5, 4.5, 19, 15, 2.5)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(6.5, 8.0)
            ctx.lineTo(6.5, 16.0)
            ctx.lineWidth = root.strokeWidth + 0.8
            ctx.stroke()
            ctx.lineWidth = root.strokeWidth
            ctx.beginPath()
            ctx.moveTo(11.0, 15.5)
            ctx.lineTo(17.5, 15.5)
            ctx.stroke()
        } else if (name === "calibrate") {
            // Precision reticle / target
            ctx.beginPath()
            ctx.arc(12, 12, 7.5, 0, Math.PI * 2)
            ctx.stroke()
            ctx.beginPath()
            ctx.arc(12, 12, 2.2, 0, Math.PI * 2)
            ctx.fill()
            ctx.beginPath()
            ctx.moveTo(12, 2.5); ctx.lineTo(12, 5.8)
            ctx.moveTo(12, 18.2); ctx.lineTo(12, 21.5)
            ctx.moveTo(2.5, 12); ctx.lineTo(5.8, 12)
            ctx.moveTo(18.2, 12); ctx.lineTo(21.5, 12)
            ctx.stroke()
        } else if (name === "osd") {
            // Overlay HUD pill + window rules layers
            rrect(3, 4, 18, 11, 2.5)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(7, 9.5); ctx.lineTo(14.5, 9.5)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(6.5, 19); ctx.lineTo(17.5, 19)
            ctx.stroke()
        } else if (name === "diagnostics") {
            // Hardware telemetry pulse wave
            ctx.beginPath()
            ctx.moveTo(2.5, 12.5)
            ctx.lineTo(6.5, 12.5)
            ctx.lineTo(9.2, 5.5)
            ctx.lineTo(14.2, 18.5)
            ctx.lineTo(17.2, 12.5)
            ctx.lineTo(21.5, 12.5)
            ctx.stroke()
        } else if (name === "pause") {
            rrect(6, 5, 4, 14, 1.2)
            ctx.fill()
            rrect(14, 5, 4, 14, 1.2)
            ctx.fill()
        } else if (name === "play") {
            ctx.beginPath()
            ctx.moveTo(7.5, 5.2)
            ctx.lineTo(18.8, 12)
            ctx.lineTo(7.5, 18.8)
            ctx.closePath()
            ctx.fill()
        } else if (name === "keyboard") {
            rrect(2.5, 5.5, 19, 13, 2.2)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(6.5, 9.5); ctx.lineTo(8.5, 9.5)
            ctx.moveTo(11.0, 9.5); ctx.lineTo(13.0, 9.5)
            ctx.moveTo(15.5, 9.5); ctx.lineTo(17.5, 9.5)
            ctx.moveTo(8.0, 14.5); ctx.lineTo(16.0, 14.5)
            ctx.stroke()
        } else if (name === "sidebar") {
            rrect(3, 4, 18, 16, 2.2)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(9.5, 4)
            ctx.lineTo(9.5, 20)
            ctx.stroke()
        } else if (name === "reset") {
            ctx.beginPath()
            ctx.arc(12, 12.5, 6.8, -Math.PI * 0.72, Math.PI * 0.95)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(5.2, 5.8)
            ctx.lineTo(5.8, 10.4)
            ctx.lineTo(10.4, 9.6)
            ctx.stroke()
        } else if (name === "plus") {
            ctx.beginPath()
            ctx.moveTo(12, 5.5); ctx.lineTo(12, 18.5)
            ctx.moveTo(5.5, 12); ctx.lineTo(18.5, 12)
            ctx.stroke()
        } else if (name === "minus") {
            ctx.beginPath()
            ctx.moveTo(6, 12); ctx.lineTo(18, 12)
            ctx.stroke()
        } else if (name === "refresh") {
            ctx.beginPath()
            ctx.arc(12, 12, 6.8, -Math.PI * 0.2, Math.PI * 1.45)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(17.8, 5.2)
            ctx.lineTo(18.6, 9.6)
            ctx.lineTo(14.2, 9.8)
            ctx.stroke()
        } else if (name === "copy") {
            rrect(8.5, 8.5, 11.5, 11.5, 2)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(5.5, 15.5)
            ctx.lineTo(5.5, 6.0)
            ctx.quadraticCurveTo(5.5, 4.0, 7.5, 4.0)
            ctx.lineTo(15.5, 4.0)
            ctx.stroke()
        } else if (name === "folder") {
            ctx.beginPath()
            ctx.moveTo(3, 7)
            ctx.quadraticCurveTo(3, 5, 5, 5)
            ctx.lineTo(9.5, 5)
            ctx.lineTo(11.5, 7.5)
            ctx.lineTo(19, 7.5)
            ctx.quadraticCurveTo(21, 7.5, 21, 9.5)
            ctx.lineTo(21, 17.5)
            ctx.quadraticCurveTo(21, 19.5, 19, 19.5)
            ctx.lineTo(5, 19.5)
            ctx.quadraticCurveTo(3, 19.5, 3, 17.5)
            ctx.closePath()
            ctx.stroke()
        } else if (name === "undo") {
            ctx.beginPath()
            ctx.moveTo(8.5, 6.5)
            ctx.lineTo(4.2, 10.5)
            ctx.lineTo(8.5, 14.5)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(4.8, 10.5)
            ctx.lineTo(14.2, 10.5)
            ctx.arc(14.2, 14.8, 4.3, -Math.PI / 2, Math.PI / 2)
            ctx.lineTo(10, 19.1)
            ctx.stroke()
        } else if (name === "edit") {
            ctx.beginPath()
            ctx.moveTo(4.5, 19.5)
            ctx.lineTo(8.5, 18.6)
            ctx.lineTo(18.8, 8.3)
            ctx.lineTo(15.7, 5.2)
            ctx.lineTo(5.4, 15.5)
            ctx.closePath()
            ctx.stroke()
        } else if (name === "close") {
            ctx.beginPath()
            ctx.moveTo(6.5, 6.5); ctx.lineTo(17.5, 17.5)
            ctx.moveTo(17.5, 6.5); ctx.lineTo(6.5, 17.5)
            ctx.stroke()
        } else if (name === "chevron-down") {
            ctx.beginPath()
            ctx.moveTo(6.5, 9.5)
            ctx.lineTo(12, 15.0)
            ctx.lineTo(17.5, 9.5)
            ctx.stroke()
        } else if (name === "check") {
            ctx.beginPath()
            ctx.moveTo(5.2, 12.6)
            ctx.lineTo(10.0, 17.2)
            ctx.lineTo(18.8, 7.2)
            ctx.stroke()
        } else if (name === "stop") {
            rrect(6.5, 6.5, 11, 11, 2)
            ctx.fill()
        } else if (name === "sliders") {
            ctx.beginPath()
            ctx.moveTo(4, 7.5); ctx.lineTo(20, 7.5)
            ctx.moveTo(4, 16.5); ctx.lineTo(20, 16.5)
            ctx.stroke()
            ctx.beginPath()
            ctx.arc(9, 7.5, 2.3, 0, Math.PI * 2)
            ctx.fill()
            ctx.beginPath()
            ctx.arc(15, 16.5, 2.3, 0, Math.PI * 2)
            ctx.fill()
        } else if (name === "warning") {
            ctx.beginPath()
            ctx.moveTo(12, 4.2)
            ctx.lineTo(20.5, 19.2)
            ctx.lineTo(3.5, 19.2)
            ctx.closePath()
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(12, 10.2); ctx.lineTo(12, 13.8)
            ctx.stroke()
            ctx.beginPath()
            ctx.arc(12, 16.6, 0.9, 0, Math.PI * 2)
            ctx.fill()
        } else if (name === "github") {
            // Minimal Git branch / repository mark
            ctx.beginPath()
            ctx.arc(7, 6.2, 2.2, 0, Math.PI * 2)
            ctx.stroke()
            ctx.beginPath()
            ctx.arc(17, 7.8, 2.2, 0, Math.PI * 2)
            ctx.stroke()
            ctx.beginPath()
            ctx.arc(7, 17.8, 2.2, 0, Math.PI * 2)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(7, 8.4)
            ctx.lineTo(7, 15.6)
            ctx.moveTo(17, 10.0)
            ctx.quadraticCurveTo(17, 14.5, 9.2, 16.6)
            ctx.stroke()
        } else if (name === "download") {
            // Update / check-for-updates arrow into tray
            ctx.beginPath()
            ctx.moveTo(12, 4.2)
            ctx.lineTo(12, 14.8)
            ctx.moveTo(8.0, 11.0)
            ctx.lineTo(12, 15.0)
            ctx.lineTo(16.0, 11.0)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(4.5, 16.5)
            ctx.lineTo(4.5, 18.2)
            ctx.quadraticCurveTo(4.5, 19.8, 6.2, 19.8)
            ctx.lineTo(17.8, 19.8)
            ctx.quadraticCurveTo(19.5, 19.8, 19.5, 18.2)
            ctx.lineTo(19.5, 16.5)
            ctx.stroke()
        } else if (name === "external") {
            // Open external URL arrow
            ctx.beginPath()
            ctx.moveTo(14.5, 4.5)
            ctx.lineTo(19.5, 4.5)
            ctx.lineTo(19.5, 9.5)
            ctx.moveTo(10.5, 13.5)
            ctx.lineTo(19.2, 4.8)
            ctx.stroke()
            ctx.beginPath()
            ctx.moveTo(17.5, 13.5)
            ctx.lineTo(17.5, 17.8)
            ctx.quadraticCurveTo(17.5, 19.5, 15.8, 19.5)
            ctx.lineTo(6.2, 19.5)
            ctx.quadraticCurveTo(4.5, 19.5, 4.5, 17.8)
            ctx.lineTo(4.5, 8.2)
            ctx.quadraticCurveTo(4.5, 6.5, 6.2, 6.5)
            ctx.lineTo(10.5, 6.5)
            ctx.stroke()
        }
    }
}
