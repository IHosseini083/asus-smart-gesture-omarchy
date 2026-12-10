import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    property bool compact: false
    property bool interactiveSelect: false
    property string selectedEdge: "left"
    signal edgeClicked(string edge)

    implicitHeight: compact ? 182 : 244
    implicitWidth: 280

    readonly property real aspect: backend.padAspectRatio > 0.5 ? backend.padAspectRatio : 1.54

    ColumnLayout {
        anchors.fill: parent
        spacing: 6

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            Rectangle {
                id: pad
                anchors.centerIn: parent
                readonly property real maxW: Math.max(80, parent.width - 4)
                readonly property real maxH: Math.max(60, parent.height - 4)
                width: Math.min(maxW, maxH * root.aspect)
                height: width / root.aspect
                radius: Math.max(8, theme.radius + 3)
                color: theme.darkBackground
                border.color: backend.liveFingers > 0
                              ? Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.80)
                              : (theme.light ? Qt.rgba(0, 0, 0, 0.16) : Qt.rgba(1, 1, 1, 0.14))
                border.width: 1.5
                clip: true

                Behavior on border.color { ColorAnimation { duration: 140 } }

                readonly property real cornerFrac: backend.cornerDeadzone

                // Subtle corner deadzone indicators
                Repeater {
                    model: [
                        { cx: 0, cy: 0 },
                        { cx: 1, cy: 0 },
                        { cx: 0, cy: 1 },
                        { cx: 1, cy: 1 }
                    ]
                    Rectangle {
                        required property var modelData
                        visible: pad.cornerFrac > 0.005
                        width: pad.width * pad.cornerFrac
                        height: pad.height * pad.cornerFrac
                        x: modelData.cx === 0 ? 0 : pad.width - width
                        y: modelData.cy === 0 ? 0 : pad.height - height
                        color: Qt.rgba(theme.foreground.r, theme.foreground.g, theme.foreground.b, 0.04)
                    }
                }

                // Left Edge Zone
                Rectangle {
                    id: leftZone
                    x: 0
                    y: pad.height * pad.cornerFrac
                    width: Math.max(14, pad.width * backend.leftZoneWidth)
                    height: pad.height * (1.0 - 2.0 * pad.cornerFrac)
                    readonly property bool isHot: (backend.liveEdge === "left" && backend.liveFingers > 0) ||
                                                  backend.calibratingEdge === "left"
                    readonly property bool isSel: root.interactiveSelect && root.selectedEdge === "left"
                    opacity: backend.leftEnabled ? 1.0 : 0.28
                    color: Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b,
                                   isHot ? 0.48 : (isSel ? 0.30 : (leftMa.containsMouse ? 0.24 : 0.14)))
                    border.color: theme.accent
                    border.width: (isHot || isSel) ? 2 : 1
                    Behavior on color { ColorAnimation { duration: 120 } }

                    Label {
                        anchors.centerIn: parent
                        text: "L"
                        font.pixelSize: 10
                        font.bold: true
                        color: theme.foreground
                    }
                    MouseArea {
                        id: leftMa
                        anchors.fill: parent
                        hoverEnabled: root.interactiveSelect
                        enabled: root.interactiveSelect
                        cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                        onClicked: root.edgeClicked("left")
                    }
                }

                // Right Edge Zone
                Rectangle {
                    id: rightZone
                    x: pad.width - width
                    y: pad.height * pad.cornerFrac
                    width: Math.max(14, pad.width * backend.rightZoneWidth)
                    height: pad.height * (1.0 - 2.0 * pad.cornerFrac)
                    readonly property bool isHot: (backend.liveEdge === "right" && backend.liveFingers > 0) ||
                                                  backend.calibratingEdge === "right"
                    readonly property bool isSel: root.interactiveSelect && root.selectedEdge === "right"
                    opacity: backend.rightEnabled ? 1.0 : 0.28
                    color: Qt.rgba(theme.cyan.r, theme.cyan.g, theme.cyan.b,
                                   isHot ? 0.48 : (isSel ? 0.30 : (rightMa.containsMouse ? 0.24 : 0.14)))
                    border.color: theme.cyan
                    border.width: (isHot || isSel) ? 2 : 1
                    Behavior on color { ColorAnimation { duration: 120 } }

                    Label {
                        anchors.centerIn: parent
                        text: "R"
                        font.pixelSize: 10
                        font.bold: true
                        color: theme.foreground
                    }
                    MouseArea {
                        id: rightMa
                        anchors.fill: parent
                        hoverEnabled: root.interactiveSelect
                        enabled: root.interactiveSelect
                        cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                        onClicked: root.edgeClicked("right")
                    }
                }

                // Top Edge Zone
                Rectangle {
                    id: topZone
                    x: pad.width * pad.cornerFrac
                    y: 0
                    width: pad.width * (1.0 - 2.0 * pad.cornerFrac)
                    height: Math.max(14, pad.height * backend.topZoneWidth)
                    readonly property bool isHot: (backend.liveEdge === "top" && backend.liveFingers > 0) ||
                                                  backend.calibratingEdge === "top"
                    readonly property bool isSel: root.interactiveSelect && root.selectedEdge === "top"
                    opacity: backend.topEnabled ? 1.0 : 0.28
                    color: Qt.rgba(theme.success.r, theme.success.g, theme.success.b,
                                   isHot ? 0.45 : (isSel ? 0.28 : (topMa.containsMouse ? 0.22 : 0.14)))
                    border.color: theme.success
                    border.width: (isHot || isSel) ? 2 : 1
                    Behavior on color { ColorAnimation { duration: 120 } }

                    Label {
                        anchors.centerIn: parent
                        text: "TOP"
                        font.pixelSize: 9
                        font.bold: true
                        color: theme.foreground
                    }
                    MouseArea {
                        id: topMa
                        anchors.fill: parent
                        hoverEnabled: root.interactiveSelect
                        enabled: root.interactiveSelect
                        cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                        onClicked: root.edgeClicked("top")
                    }
                }

                // Bottom Edge Zone
                Rectangle {
                    id: bottomZone
                    x: pad.width * pad.cornerFrac
                    y: pad.height - height
                    width: pad.width * (1.0 - 2.0 * pad.cornerFrac)
                    height: Math.max(14, pad.height * backend.bottomZoneWidth)
                    readonly property bool isHot: (backend.liveEdge === "bottom" && backend.liveFingers > 0) ||
                                                  backend.calibratingEdge === "bottom"
                    readonly property bool isSel: root.interactiveSelect && root.selectedEdge === "bottom"
                    opacity: backend.bottomEnabled ? 1.0 : 0.24
                    color: Qt.rgba(theme.blue.r, theme.blue.g, theme.blue.b,
                                   isHot ? 0.45 : (isSel ? 0.28 : (bottomMa.containsMouse ? 0.22 : 0.14)))
                    border.color: theme.blue
                    border.width: (isHot || isSel) ? 2 : 1
                    Behavior on color { ColorAnimation { duration: 120 } }

                    Label {
                        anchors.centerIn: parent
                        text: "BOTTOM"
                        font.pixelSize: 9
                        font.bold: true
                        color: theme.foreground
                    }
                    MouseArea {
                        id: bottomMa
                        anchors.fill: parent
                        hoverEnabled: root.interactiveSelect
                        enabled: root.interactiveSelect
                        cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                        onClicked: root.edgeClicked("bottom")
                    }
                }

                // Live Calibration Suggested Band Overlay
                Rectangle {
                    visible: backend.calibratingEdge !== "" && backend.calibrationSamples > 0
                    color: Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.22)
                    border.color: theme.accent
                    border.width: 2
                    x: {
                        if (backend.calibratingEdge === "left") return 0
                        if (backend.calibratingEdge === "right") return pad.width * (1.0 - backend.calibrationSuggestedWidth)
                        return pad.width * pad.cornerFrac
                    }
                    y: {
                        if (backend.calibratingEdge === "top") return 0
                        if (backend.calibratingEdge === "bottom") return pad.height * (1.0 - backend.calibrationSuggestedWidth)
                        return pad.height * pad.cornerFrac
                    }
                    width: (backend.calibratingEdge === "left" || backend.calibratingEdge === "right")
                           ? pad.width * backend.calibrationSuggestedWidth
                           : pad.width * (1.0 - 2.0 * pad.cornerFrac)
                    height: (backend.calibratingEdge === "top" || backend.calibratingEdge === "bottom")
                            ? pad.height * backend.calibrationSuggestedWidth
                            : pad.height * (1.0 - 2.0 * pad.cornerFrac)
                }

                // Live finger stroke trail
                Repeater {
                    model: backend.liveTrail
                    Rectangle {
                        required property int index
                        required property var modelData
                        readonly property real frac: (index + 1) / Math.max(1, backend.liveTrail.length)
                        width: 4 + frac * 6
                        height: width
                        radius: width / 2
                        x: modelData.x * pad.width - width / 2
                        y: modelData.y * pad.height - height / 2
                        color: theme.accent
                        opacity: frac * 0.55
                    }
                }

                // Center readout constrained inside active zones
                ColumnLayout {
                    anchors.centerIn: parent
                    width: Math.max(40, pad.width - leftZone.width - rightZone.width - 12)
                    spacing: 2

                    Label {
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                        elide: Text.ElideRight
                        text: {
                            if (backend.calibratingEdge !== "") {
                                return "SLIDE " + backend.calibratingEdge.toUpperCase() + " EDGE"
                            }
                            if (backend.liveFingers > 0) {
                                return backend.liveState.toUpperCase() + " · " + backend.liveEdge.toUpperCase()
                            }
                            return backend.daemonRunning ? "Touchpad Ready" : "Service Offline"
                        }
                        font.pixelSize: theme.textSize - 1
                        font.weight: Font.DemiBold
                        color: backend.calibratingEdge !== "" ? theme.accent : theme.muted
                    }

                    Label {
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                        elide: Text.ElideRight
                        visible: text !== ""
                        text: backend.lastGesture
                        font.pixelSize: theme.textSize - 1
                        color: theme.foreground
                        opacity: 0.88
                    }
                }

                // Live finger contact dot with halo
                Rectangle {
                    visible: backend.liveFingers > 0
                    width: backend.liveState === "active" ? 24 : 16
                    height: width
                    radius: width / 2
                    x: Math.max(0, Math.min(pad.width - width, backend.liveX * pad.width - width / 2))
                    y: Math.max(0, Math.min(pad.height - height, backend.liveY * pad.height - height / 2))
                    color: Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.28)
                    border.color: theme.accent
                    border.width: 2

                    Rectangle {
                        anchors.centerIn: parent
                        width: 8
                        height: 8
                        radius: 4
                        color: theme.foreground
                    }

                    Behavior on width { NumberAnimation { duration: 80 } }
                }
            }
        }

        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
            text: Math.round(backend.padWidthMm) + " × " + Math.round(backend.padHeightMm) + " mm" +
                  (root.interactiveSelect ? " · Click an edge to edit" : "")
            font.pixelSize: theme.textSize - 2
            font.family: "monospace"
            color: theme.muted
        }
    }
}
