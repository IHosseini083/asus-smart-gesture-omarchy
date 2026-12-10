import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Item {
    id: root

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth
        clip: true

        ColumnLayout {
            width: parent.width
            spacing: 14

            // Top Row: Live Touchpad Canvas + Live Gesture Event Feed
            RowLayout {
                Layout.fillWidth: true
                spacing: 14

                // Live Visualizer Card
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 440
                    radius: theme.radius
                    color: theme.surface
                    border.color: backend.calibratingEdge !== ""
                                  ? theme.accent
                                  : Qt.rgba(theme.border.r, theme.border.g, theme.border.b, 0.7)
                    border.width: backend.calibratingEdge !== "" ? 1.5 : 1
                    implicitHeight: vizCol.implicitHeight + 28

                    ColumnLayout {
                        id: vizCol
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 10

                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                text: backend.calibratingEdge !== ""
                                      ? ("Calibrating " + backend.calibratingEdge.toUpperCase() + " Edge" +
                                         (backend.wizardActive ? (" · Step " + (backend.wizardStep + 1) + "/3") : ""))
                                      : "Live Touchpad Visualizer"
                                font.pixelSize: theme.textSize + 2
                                font.weight: Font.DemiBold
                                color: backend.calibratingEdge !== "" ? theme.accent : theme.foreground
                                Layout.fillWidth: true
                            }

                            Switch {
                                text: "Safe Test Mode"
                                checked: backend.testSandboxActive
                                onToggled: backend.testSandboxActive = checked
                            }
                        }

                        TouchpadCanvas {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 240
                        }

                        // Real-time Telemetry Strip
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 14

                            Label {
                                text: "X " + (backend.liveX * 100).toFixed(1) + "%"
                                font.family: "monospace"
                                font.pixelSize: theme.textSize - 1
                                color: theme.foreground
                            }
                            Label {
                                text: "Y " + (backend.liveY * 100).toFixed(1) + "%"
                                font.family: "monospace"
                                font.pixelSize: theme.textSize - 1
                                color: theme.foreground
                            }
                            Label {
                                text: "Fingers " + backend.liveFingers
                                font.family: "monospace"
                                font.pixelSize: theme.textSize - 1
                                color: theme.muted
                            }
                            Item { Layout.fillWidth: true }
                            Label {
                                text: backend.liveState.toUpperCase()
                                font.family: "monospace"
                                font.pixelSize: theme.textSize - 1
                                font.bold: true
                                color: backend.liveState === "active" ? theme.accent : theme.muted
                            }
                        }
                    }
                }

                // Live Gesture Feed Card
                Rectangle {
                    Layout.preferredWidth: 230
                    Layout.fillHeight: true
                    radius: theme.radius
                    color: theme.surface
                    border.color: Qt.rgba(theme.border.r, theme.border.g, theme.border.b, 0.7)
                    border.width: 1

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 8

                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                text: "Recent Gestures"
                                font.pixelSize: theme.textSize + 1
                                font.weight: Font.DemiBold
                                color: theme.foreground
                                Layout.fillWidth: true
                            }
                            OmarchyButton {
                                variant: "ghost"
                                text: "Clear"
                                implicitHeight: 26
                                leftPadding: 8
                                rightPadding: 8
                                visible: backend.recentGestures.length > 0
                                onClicked: backend.clearRecentGestures()
                            }
                        }

                        Label {
                            visible: backend.recentGestures.length === 0
                            text: "Slide along any touchpad edge to see recognized gestures appear here in real time."
                            font.pixelSize: theme.textSize - 1
                            color: theme.muted
                            wrapMode: Text.Wrap
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            verticalAlignment: Text.AlignVCenter
                        }

                        Repeater {
                            model: backend.recentGestures

                            Rectangle {
                                required property var modelData
                                Layout.fillWidth: true
                                radius: Math.min(6, theme.radius)
                                color: theme.darkBackground
                                implicitHeight: feedRow.implicitHeight + 10

                                RowLayout {
                                    id: feedRow
                                    anchors.fill: parent
                                    anchors.leftMargin: 8
                                    anchors.rightMargin: 8
                                    spacing: 6

                                    Label {
                                        text: modelData.edge.toUpperCase()
                                        font.pixelSize: 9
                                        font.bold: true
                                        color: theme.accent
                                    }
                                    Label {
                                        text: modelData.summary
                                        font.pixelSize: theme.textSize - 1
                                        color: theme.foreground
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }
                                    Label {
                                        text: modelData.time
                                        font.pixelSize: 10
                                        font.family: "monospace"
                                        color: theme.muted
                                    }
                                }
                            }
                        }

                        Item { Layout.fillHeight: true }
                    }
                }
            }

            // Guided Calibration Controls Card
            Rectangle {
                Layout.fillWidth: true
                radius: theme.radius
                color: theme.surface
                border.color: Qt.rgba(theme.border.r, theme.border.g, theme.border.b, 0.7)
                border.width: 1
                implicitHeight: calCol.implicitHeight + 28

                ColumnLayout {
                    id: calCol
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 12

                    RowLayout {
                        Layout.fillWidth: true
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Label {
                                text: backend.calibratingEdge === ""
                                      ? "Guided Edge Calibration"
                                      : ("Slide comfortably along your " + backend.calibratingEdge.toUpperCase() + " edge")
                                font.pixelSize: theme.textSize + 2
                                font.weight: Font.DemiBold
                                color: theme.foreground
                            }
                            Label {
                                text: backend.calibratingEdge === ""
                                      ? "Measure your natural finger reach in safe test mode (system volume and brightness won't change while calibrating)."
                                      : ("Samples: " + backend.calibrationSamples + " / 20 · Suggested zone: " +
                                         Math.round(backend.calibrationSuggestedWidth * 100) + "% (" +
                                         backend.calibrationSuggestedMm.toFixed(1) + " mm)")
                                font.pixelSize: theme.textSize - 1
                                color: theme.muted
                                wrapMode: Text.Wrap
                                Layout.fillWidth: true
                            }
                        }

                        OmarchyButton {
                            visible: backend.calibratingEdge === ""
                            variant: "primary"
                            text: "Start Guided Wizard"
                            onClicked: backend.startCalibrationWizard()
                        }
                    }

                    // Sample Progress Bar (active during calibration)
                    ProgressBar {
                        visible: backend.calibratingEdge !== ""
                        Layout.fillWidth: true
                        value: backend.calibrationProgress
                    }

                    // Idle quick single-edge calibrate buttons
                    RowLayout {
                        visible: backend.calibratingEdge === ""
                        spacing: 8
                        OmarchyButton { text: "Calibrate Left"; onClicked: backend.startCalibration("left") }
                        OmarchyButton { text: "Calibrate Right"; onClicked: backend.startCalibration("right") }
                        OmarchyButton { text: "Calibrate Top"; onClicked: backend.startCalibration("top") }
                        OmarchyButton { text: "Calibrate Bottom"; onClicked: backend.startCalibration("bottom") }
                        Item { Layout.fillWidth: true }
                    }

                    // Active calibration action buttons
                    RowLayout {
                        visible: backend.calibratingEdge !== ""
                        spacing: 8

                        OmarchyButton {
                            variant: "primary"
                            enabled: backend.calibrationSamples > 0
                            text: backend.wizardActive
                                  ? (backend.wizardStep < 2 ? "Apply & Next Edge" : "Apply & Finish")
                                  : "Apply Measured Zone"
                            onClicked: backend.wizardActive ? backend.advanceWizardStep(true) : backend.finishCalibration(true)
                        }

                        OmarchyButton {
                            visible: backend.wizardActive
                            text: "Skip Edge"
                            onClicked: backend.advanceWizardStep(false)
                        }

                        OmarchyButton {
                            variant: "ghost"
                            text: "Cancel"
                            onClicked: backend.finishCalibration(false)
                        }
                    }
                }
            }

            // Global Signal Filtering & Deadzone Tuning
            Rectangle {
                Layout.fillWidth: true
                radius: theme.radius
                color: theme.surface
                border.color: Qt.rgba(theme.border.r, theme.border.g, theme.border.b, 0.7)
                border.width: 1
                implicitHeight: tuneCol.implicitHeight + 28

                ColumnLayout {
                    id: tuneCol
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 10

                    Label {
                        text: "Precision & Filtering"
                        font.pixelSize: theme.textSize + 2
                        font.weight: Font.DemiBold
                        color: theme.foreground
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        columnSpacing: 18
                        rowSpacing: 10

                        Label {
                            text: "Corner deadzone (" + Math.round(backend.cornerDeadzone * 100) + "%)"
                            color: theme.muted
                            font.pixelSize: theme.textSize
                        }
                        Slider {
                            Layout.fillWidth: true
                            from: 0.0; to: 0.22; stepSize: 0.01
                            value: backend.cornerDeadzone
                            onMoved: backend.cornerDeadzone = value
                        }

                        Label {
                            text: "Movement smoothing (EMA α = " + backend.smoothingAlpha.toFixed(2) + ")"
                            color: theme.muted
                            font.pixelSize: theme.textSize
                        }
                        Slider {
                            Layout.fillWidth: true
                            from: 0.10; to: 1.00; stepSize: 0.05
                            value: backend.smoothingAlpha
                            onMoved: backend.smoothingAlpha = value
                        }

                        Label {
                            text: "Minimum hold before activation (" + backend.minGestureDurationMs + " ms)"
                            color: theme.muted
                            font.pixelSize: theme.textSize
                        }
                        Slider {
                            Layout.fillWidth: true
                            from: 0; to: 150; stepSize: 5
                            value: backend.minGestureDurationMs
                            onMoved: backend.minGestureDurationMs = Math.round(value)
                        }
                    }
                }
            }
        }
    }
}
