import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    readonly property bool narrowTop: scroll.availableWidth < 600
    readonly property bool narrowHeader: scroll.availableWidth < 480
    readonly property color hairline: theme.light ? Qt.rgba(0, 0, 0, 0.10) : Qt.rgba(1, 1, 1, 0.08)

    ScrollView {
        id: scroll
        anchors.fill: parent
        contentWidth: availableWidth
        clip: true
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
        ScrollBar.vertical: OmarchyScrollBar {}

        ColumnLayout {
            width: scroll.availableWidth - (scroll.ScrollBar.vertical.size < 1.0 ? 8 : 0)
            spacing: 14

            // Top Section: Live Touchpad Visualizer + Live Gesture Feed (stacks cleanly when tiled)
            GridLayout {
                Layout.fillWidth: true
                columns: root.narrowTop ? 1 : 2
                columnSpacing: 14
                rowSpacing: 14

                // Live Visualizer Card
                OmarchySectionCard {
                    Layout.fillWidth: true
                    highlighted: backend.calibratingEdge !== ""
                    implicitHeight: vizCol.implicitHeight + 28

                    ColumnLayout {
                        id: vizCol
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 10

                        GridLayout {
                            Layout.fillWidth: true
                            columns: root.narrowHeader ? 1 : 2
                            columnSpacing: 10
                            rowSpacing: 6

                            Label {
                                text: backend.calibratingEdge !== ""
                                      ? ("Calibrating " + backend.calibratingEdge.toUpperCase() + " Edge" +
                                         (backend.wizardActive ? (" · Step " + (backend.wizardStep + 1) + "/3") : ""))
                                      : "Live Touchpad Visualizer"
                                font.pixelSize: theme.textSize + 2
                                font.weight: Font.DemiBold
                                color: backend.calibratingEdge !== "" ? theme.accent : theme.foreground
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }

                            OmarchySwitch {
                                text: "Safe test mode"
                                checked: backend.testSandboxActive
                                onToggled: backend.testSandboxActive = checked
                            }
                        }

                        TouchpadCanvas {
                            Layout.fillWidth: true
                            Layout.preferredHeight: root.narrowTop ? 200 : 232
                        }

                        // Real-time Telemetry Strip
                        Flow {
                            Layout.fillWidth: true
                            spacing: 12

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
                OmarchySectionCard {
                    Layout.preferredWidth: root.narrowTop ? -1 : 240
                    Layout.fillWidth: root.narrowTop
                    Layout.fillHeight: !root.narrowTop
                    implicitHeight: feedCol.implicitHeight + 28

                    ColumnLayout {
                        id: feedCol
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
                                compact: true
                                variant: "ghost"
                                text: "Clear"
                                implicitHeight: 26
                                visible: backend.recentGestures.length > 0
                                onClicked: backend.clearRecentGestures()
                            }
                        }

                        Label {
                            visible: backend.recentGestures.length === 0
                            text: "Slide along any touchpad edge to inspect recognized gestures in real time."
                            font.pixelSize: theme.textSize - 1
                            color: theme.muted
                            wrapMode: Text.Wrap
                            Layout.fillWidth: true
                            Layout.fillHeight: !root.narrowTop
                            verticalAlignment: Text.AlignVCenter
                        }

                        Repeater {
                            model: backend.recentGestures

                            Rectangle {
                                required property var modelData
                                Layout.fillWidth: true
                                radius: Math.min(6, theme.radius)
                                color: theme.darkBackground
                                border.color: root.hairline
                                border.width: 1
                                implicitHeight: feedRow.implicitHeight + 12

                                RowLayout {
                                    id: feedRow
                                    anchors.fill: parent
                                    anchors.leftMargin: 9
                                    anchors.rightMargin: 9
                                    spacing: 6

                                    Label {
                                        text: modelData.edge.toUpperCase()
                                        font.pixelSize: 10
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

                        Item { Layout.fillHeight: !root.narrowTop }
                    }
                }
            }

            // Guided Calibration Controls Card
            OmarchySectionCard {
                Layout.fillWidth: true
                implicitHeight: calCol.implicitHeight + 30

                ColumnLayout {
                    id: calCol
                    anchors.fill: parent
                    anchors.margins: 15
                    spacing: 12

                    GridLayout {
                        Layout.fillWidth: true
                        columns: root.narrowHeader ? 1 : 2
                        columnSpacing: 14
                        rowSpacing: 10

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 3

                            Label {
                                text: backend.calibratingEdge === ""
                                      ? "Guided Edge Calibration"
                                      : ("Slide comfortably along your " + backend.calibratingEdge.toUpperCase() + " edge")
                                font.pixelSize: theme.textSize + 2
                                font.weight: Font.DemiBold
                                color: theme.foreground
                                wrapMode: Text.Wrap
                                Layout.fillWidth: true
                            }
                            Label {
                                text: backend.calibratingEdge === ""
                                      ? "Measure your natural finger reach in safe test mode (system volume and brightness stay untouched while calibrating)."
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
                            iconName: "calibrate"
                            text: "Start Guided Wizard"
                            Layout.alignment: root.narrowHeader ? Qt.AlignLeft : Qt.AlignRight | Qt.AlignVCenter
                            onClicked: backend.startCalibrationWizard()
                        }
                    }

                    // Sample Progress Bar (active during calibration)
                    ProgressBar {
                        visible: backend.calibratingEdge !== ""
                        Layout.fillWidth: true
                        value: backend.calibrationProgress
                    }

                    // Idle quick single-edge calibrate buttons (2x2 on narrow, 4x1 on wide)
                    GridLayout {
                        visible: backend.calibratingEdge === ""
                        Layout.fillWidth: true
                        columns: scroll.availableWidth < 500 ? 2 : 4
                        columnSpacing: 8
                        rowSpacing: 8

                        OmarchyButton { Layout.fillWidth: true; compact: true; text: "Calibrate Left";   onClicked: backend.startCalibration("left") }
                        OmarchyButton { Layout.fillWidth: true; compact: true; text: "Calibrate Right";  onClicked: backend.startCalibration("right") }
                        OmarchyButton { Layout.fillWidth: true; compact: true; text: "Calibrate Top";    onClicked: backend.startCalibration("top") }
                        OmarchyButton { Layout.fillWidth: true; compact: true; text: "Calibrate Bottom"; onClicked: backend.startCalibration("bottom") }
                    }

                    // Active calibration action buttons
                    Flow {
                        visible: backend.calibratingEdge !== ""
                        Layout.fillWidth: true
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
            OmarchySectionCard {
                Layout.fillWidth: true
                implicitHeight: tuneCol.implicitHeight + 30

                ColumnLayout {
                    id: tuneCol
                    anchors.fill: parent
                    anchors.margins: 15
                    spacing: 12

                    Label {
                        text: "Precision & Filtering"
                        font.pixelSize: theme.textSize + 2
                        font.weight: Font.DemiBold
                        color: theme.foreground
                    }

                    OmarchySliderRow {
                        label: "Corner deadzone"
                        valueText: Math.round(backend.cornerDeadzone * 100) + "%"
                        from: 0.0
                        to: 0.22
                        stepSize: 0.01
                        value: backend.cornerDeadzone
                        onMoved: function(v) { backend.cornerDeadzone = v }
                    }

                    OmarchySliderRow {
                        label: "Movement smoothing (EMA α)"
                        valueText: backend.smoothingAlpha.toFixed(2)
                        from: 0.10
                        to: 1.00
                        stepSize: 0.05
                        value: backend.smoothingAlpha
                        onMoved: function(v) { backend.smoothingAlpha = v }
                    }

                    OmarchySliderRow {
                        label: "Minimum hold before activation"
                        valueText: backend.minGestureDurationMs + " ms"
                        from: 0
                        to: 150
                        stepSize: 5
                        value: backend.minGestureDurationMs
                        onMoved: function(v) { backend.minGestureDurationMs = Math.round(v) }
                    }
                }
            }
        }
    }
}
