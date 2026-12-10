import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ScrollView {
    id: root

    contentWidth: availableWidth
    clip: true

    ColumnLayout {
        width: root.availableWidth
        spacing: 14

        Rectangle {
            Layout.fillWidth: true
            radius: theme.radius
            color: theme.surface
            border.color: theme.border
            border.width: 1
            implicitHeight: calCol.implicitHeight + 28

            ColumnLayout {
                id: calCol
                anchors.fill: parent
                anchors.margins: 16
                spacing: 12

                Label {
                    text: "Interactive Touchpad Visualizer & Calibration"
                    font.pixelSize: 16
                    font.bold: true
                    color: theme.foreground
                }

                Label {
                    text: backend.daemonRunning
                          ? "Touch any edge of your touchpad to see real-time coordinates, zone activation, and gesture triggers. Click an edge button below to measure your natural finger width."
                          : "Start the gesture service to stream live touchpad touches here. You can still adjust zones visually below."
                    font.pixelSize: 12
                    color: theme.muted
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }

                TouchpadCanvas {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 260
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 16

                    Label {
                        text: "X: " + (backend.liveX * 100).toFixed(1) + "%"
                        font.family: "monospace"
                        color: theme.foreground
                    }
                    Label {
                        text: "Y: " + (backend.liveY * 100).toFixed(1) + "%"
                        font.family: "monospace"
                        color: theme.foreground
                    }
                    Label {
                        text: "Fingers: " + backend.liveFingers
                        font.family: "monospace"
                        color: theme.foreground
                    }
                    Label {
                        text: "State: " + backend.liveState
                        font.family: "monospace"
                        color: theme.accent
                    }
                    Item { Layout.fillWidth: true }
                }
            }
        }

        // Calibration Controls Card
        Rectangle {
            Layout.fillWidth: true
            radius: theme.radius
            color: theme.surface
            border.color: theme.border
            border.width: 1
            implicitHeight: btnCol.implicitHeight + 24

            ColumnLayout {
                id: btnCol
                anchors.fill: parent
                anchors.margins: 14
                spacing: 12

                Label {
                    text: backend.calibratingEdge === ""
                          ? "Calibrate an Edge Zone"
                          : "Calibrating " + backend.calibratingEdge.toUpperCase() + " edge (" +
                            backend.calibrationSamples + " samples · suggested width: " +
                            Math.round(backend.calibrationSuggestedWidth * 100) + "%)"
                    font.pixelSize: 14
                    font.bold: true
                    color: theme.foreground
                }

                RowLayout {
                    spacing: 8
                    visible: backend.calibratingEdge === ""

                    Button {
                        text: "Calibrate Left"
                        Material.roundedScale: theme.radius
                        onClicked: backend.startCalibration("left")
                    }
                    Button {
                        text: "Calibrate Right"
                        Material.roundedScale: theme.radius
                        onClicked: backend.startCalibration("right")
                    }
                    Button {
                        text: "Calibrate Top"
                        Material.roundedScale: theme.radius
                        onClicked: backend.startCalibration("top")
                    }
                    Button {
                        text: "Calibrate Bottom"
                        Material.roundedScale: theme.radius
                        onClicked: backend.startCalibration("bottom")
                    }
                }

                RowLayout {
                    spacing: 8
                    visible: backend.calibratingEdge !== ""

                    Button {
                        id: applyCalBtn
                        text: "Apply Measured Zone"
                        highlighted: true
                        enabled: backend.calibrationSamples > 0
                        Material.roundedScale: theme.radius
                        contentItem: Label {
                            text: applyCalBtn.text
                            color: theme.accentForeground
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: backend.finishCalibration(true)
                    }
                    Button {
                        text: "Cancel"
                        Material.roundedScale: theme.radius
                        onClicked: backend.finishCalibration(false)
                    }
                }

                GridLayout {
                    Layout.fillWidth: true
                    columns: 2
                    columnSpacing: 16
                    rowSpacing: 8

                    Label { text: "Corner deadzone (" + Math.round(backend.cornerDeadzone * 100) + "%)"; color: theme.muted; font.pixelSize: 12 }
                    Slider {
                        Layout.fillWidth: true
                        from: 0.0; to: 0.22; stepSize: 0.01
                        value: backend.cornerDeadzone
                        onMoved: backend.cornerDeadzone = value
                    }

                    Label { text: "Movement smoothing (EMA α=" + backend.smoothingAlpha.toFixed(2) + ")"; color: theme.muted; font.pixelSize: 12 }
                    Slider {
                        Layout.fillWidth: true
                        from: 0.10; to: 1.00; stepSize: 0.05
                        value: backend.smoothingAlpha
                        onMoved: backend.smoothingAlpha = value
                    }
                }
            }
        }
    }
}
