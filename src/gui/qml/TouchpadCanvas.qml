import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    property bool compact: false

    implicitHeight: compact ? 185 : 250
    implicitWidth: 380

    Rectangle {
        id: pad
        anchors.centerIn: parent
        width: Math.min(parent.width, height * 1.58)
        height: parent.height - 8
        radius: Math.max(8, theme.radius + 2)
        color: theme.surfaceElevated
        border.color: theme.border
        border.width: 1.5
        clip: true

        readonly property real cornerFrac: backend.cornerDeadzone

        // Left Edge Zone (Volume)
        Rectangle {
            visible: backend.leftEnabled
            x: 0
            y: pad.height * pad.cornerFrac
            width: Math.max(10, pad.width * backend.leftZoneWidth)
            height: pad.height * (1.0 - 2.0 * pad.cornerFrac)
            color: Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b,
                           backend.liveEdge === "left" && backend.liveFingers > 0 ? 0.55 : 0.24)
            border.color: theme.accent
            border.width: backend.calibratingEdge === "left" ? 2 : 1

            Label {
                anchors.centerIn: parent
                text: "L"
                font.pixelSize: 11
                font.bold: true
                color: theme.foreground
            }
        }

        // Right Edge Zone (Brightness)
        Rectangle {
            visible: backend.rightEnabled
            x: pad.width - width
            y: pad.height * pad.cornerFrac
            width: Math.max(10, pad.width * backend.rightZoneWidth)
            height: pad.height * (1.0 - 2.0 * pad.cornerFrac)
            color: Qt.rgba(theme.success.r, theme.success.g, theme.success.b,
                           backend.liveEdge === "right" && backend.liveFingers > 0 ? 0.55 : 0.22)
            border.color: theme.success
            border.width: backend.calibratingEdge === "right" ? 2 : 1

            Label {
                anchors.centerIn: parent
                text: "R"
                font.pixelSize: 11
                font.bold: true
                color: theme.foreground
            }
        }

        // Top Edge Zone (Media)
        Rectangle {
            visible: backend.topEnabled
            x: pad.width * pad.cornerFrac
            y: 0
            width: pad.width * (1.0 - 2.0 * pad.cornerFrac)
            height: Math.max(10, pad.height * backend.topZoneWidth)
            color: Qt.rgba(theme.warning.r, theme.warning.g, theme.warning.b,
                           backend.liveEdge === "top" && backend.liveFingers > 0 ? 0.50 : 0.20)
            border.color: theme.warning
            border.width: backend.calibratingEdge === "top" ? 2 : 1

            Label {
                anchors.centerIn: parent
                text: "TOP"
                font.pixelSize: 10
                font.bold: true
                color: theme.foreground
            }
        }

        // Bottom Edge Zone (Optional Workspace / Custom)
        Rectangle {
            visible: backend.bottomEnabled
            x: pad.width * pad.cornerFrac
            y: pad.height - height
            width: pad.width * (1.0 - 2.0 * pad.cornerFrac)
            height: Math.max(10, pad.height * backend.bottomZoneWidth)
            color: Qt.rgba(theme.muted.r, theme.muted.g, theme.muted.b,
                           backend.liveEdge === "bottom" && backend.liveFingers > 0 ? 0.50 : 0.22)
            border.color: theme.muted
            border.width: backend.calibratingEdge === "bottom" ? 2 : 1

            Label {
                anchors.centerIn: parent
                text: "BOTTOM"
                font.pixelSize: 10
                font.bold: true
                color: theme.foreground
            }
        }

        // Subtle center guide
        ColumnLayout {
            anchors.centerIn: parent
            spacing: 4

            Label {
                Layout.alignment: Qt.AlignHCenter
                text: backend.liveFingers > 0
                      ? (backend.liveState.toUpperCase() + " · " + backend.liveEdge.toUpperCase())
                      : (backend.daemonRunning ? "Normal Touchpad Area" : "Preview Mode")
                font.pixelSize: 12
                font.weight: Font.Medium
                color: theme.muted
            }

            Label {
                Layout.alignment: Qt.AlignHCenter
                text: "Last: " + backend.lastGesture
                font.pixelSize: 11
                color: theme.foreground
                opacity: 0.85
            }
        }

        // Live finger contact dot
        Rectangle {
            visible: backend.liveFingers > 0
            width: backend.liveState === "active" ? 20 : 14
            height: width
            radius: width / 2
            x: Math.max(0, Math.min(pad.width - width, backend.liveX * pad.width - width / 2))
            y: Math.max(0, Math.min(pad.height - height, backend.liveY * pad.height - height / 2))
            color: backend.liveState === "active" ? theme.accent : theme.foreground
            border.color: theme.background
            border.width: 2

            Behavior on width { NumberAnimation { duration: 90 } }
        }
    }
}
