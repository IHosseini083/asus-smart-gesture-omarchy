import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ScrollView {
    id: root
    signal openDiagnostics()

    contentWidth: availableWidth
    clip: true

    ColumnLayout {
        width: root.availableWidth
        spacing: 14

        FirstRunBanner {
            Layout.fillWidth: true
            visible: backend.needsFirstRun
            onOpenDiagnostics: root.openDiagnostics()
        }

        // Top Live Preview + Master Toggle Card
        Rectangle {
            Layout.fillWidth: true
            radius: theme.radius
            color: theme.surface
            border.color: theme.border
            border.width: 1
            implicitHeight: previewRow.implicitHeight + 24

            RowLayout {
                id: previewRow
                anchors.fill: parent
                anchors.margins: 12
                spacing: 16

                TouchpadCanvas {
                    Layout.preferredWidth: 270
                    Layout.preferredHeight: 170
                    compact: true
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: "Edge Gestures"
                            font.pixelSize: 16
                            font.bold: true
                            color: theme.foreground
                            Layout.fillWidth: true
                        }
                        Switch {
                            checked: backend.gesturesEnabled
                            onToggled: backend.gesturesEnabled = checked
                        }
                    }

                    Label {
                        text: "Slide along the outer touchpad borders while keeping normal pointer movement, clicks, and Hyprland multi-finger gestures untouched."
                        font.pixelSize: 12
                        color: theme.muted
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                    }

                    RowLayout {
                        spacing: 12
                        CheckBox {
                            text: "Cancel on multi-touch"
                            checked: backend.cancelOnMultitouch
                            onToggled: backend.cancelOnMultitouch = checked
                        }
                        CheckBox {
                            text: "Cancel on click"
                            checked: backend.cancelOnClick
                            onToggled: backend.cancelOnClick = checked
                        }
                    }
                }
            }
        }

        // Left Edge — Volume Control
        Rectangle {
            Layout.fillWidth: true
            radius: theme.radius
            color: theme.surface
            border.color: theme.border
            border.width: 1
            implicitHeight: leftCol.implicitHeight + 24

            ColumnLayout {
                id: leftCol
                anchors.fill: parent
                anchors.margins: 14
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: "Left Edge — Volume Control"
                        font.pixelSize: 14
                        font.bold: true
                        color: theme.foreground
                        Layout.fillWidth: true
                    }
                    Switch {
                        checked: backend.leftEnabled
                        onToggled: backend.leftEnabled = checked
                    }
                }

                GridLayout {
                    Layout.fillWidth: true
                    columns: 2
                    columnSpacing: 16
                    rowSpacing: 8
                    enabled: backend.leftEnabled

                    Label { text: "Zone width (" + Math.round(backend.leftZoneWidth * 100) + "%)"; color: theme.muted; font.pixelSize: 12 }
                    Slider {
                        Layout.fillWidth: true
                        from: 0.04; to: 0.25; stepSize: 0.01
                        value: backend.leftZoneWidth
                        onMoved: backend.leftZoneWidth = value
                    }

                    Label { text: "Volume step (" + backend.volumeStep + "% per tick)"; color: theme.muted; font.pixelSize: 12 }
                    Slider {
                        Layout.fillWidth: true
                        from: 1; to: 15; stepSize: 1
                        value: backend.volumeStep
                        onMoved: backend.volumeStep = Math.round(value)
                    }

                    Label { text: "Slide sensitivity (step travel " + Math.round(backend.leftStepDistance * 100) + "%)"; color: theme.muted; font.pixelSize: 12 }
                    Slider {
                        Layout.fillWidth: true
                        from: 0.02; to: 0.14; stepSize: 0.005
                        value: backend.leftStepDistance
                        onMoved: backend.leftStepDistance = value
                    }

                    Label { text: "Slide up / down actions"; color: theme.muted; font.pixelSize: 12 }
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        ComboBox {
                            Layout.fillWidth: true
                            model: backend.availableActions
                            currentIndex: Math.max(0, backend.availableActions.indexOf(backend.leftActionIncrease))
                            onActivated: backend.leftActionIncrease = currentText
                        }
                        ComboBox {
                            Layout.fillWidth: true
                            model: backend.availableActions
                            currentIndex: Math.max(0, backend.availableActions.indexOf(backend.leftActionDecrease))
                            onActivated: backend.leftActionDecrease = currentText
                        }
                    }

                    CheckBox {
                        text: "Invert direction"
                        checked: backend.leftInvert
                        onToggled: backend.leftInvert = checked
                    }
                    RowLayout {
                        spacing: 8
                        Label { text: "Max volume: " + backend.volumeMax + "%"; color: theme.muted; font.pixelSize: 12 }
                        Slider {
                            Layout.fillWidth: true
                            from: 80; to: 150; stepSize: 5
                            value: backend.volumeMax
                            onMoved: backend.volumeMax = Math.round(value)
                        }
                    }
                }
            }
        }

        // Right Edge — Display Brightness
        Rectangle {
            Layout.fillWidth: true
            radius: theme.radius
            color: theme.surface
            border.color: theme.border
            border.width: 1
            implicitHeight: rightCol.implicitHeight + 24

            ColumnLayout {
                id: rightCol
                anchors.fill: parent
                anchors.margins: 14
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: "Right Edge — Display Brightness"
                        font.pixelSize: 14
                        font.bold: true
                        color: theme.foreground
                        Layout.fillWidth: true
                    }
                    Switch {
                        checked: backend.rightEnabled
                        onToggled: backend.rightEnabled = checked
                    }
                }

                GridLayout {
                    Layout.fillWidth: true
                    columns: 2
                    columnSpacing: 16
                    rowSpacing: 8
                    enabled: backend.rightEnabled

                    Label { text: "Zone width (" + Math.round(backend.rightZoneWidth * 100) + "%)"; color: theme.muted; font.pixelSize: 12 }
                    Slider {
                        Layout.fillWidth: true
                        from: 0.04; to: 0.25; stepSize: 0.01
                        value: backend.rightZoneWidth
                        onMoved: backend.rightZoneWidth = value
                    }

                    Label { text: "Brightness step (" + backend.brightnessStep + "% per tick)"; color: theme.muted; font.pixelSize: 12 }
                    Slider {
                        Layout.fillWidth: true
                        from: 1; to: 15; stepSize: 1
                        value: backend.brightnessStep
                        onMoved: backend.brightnessStep = Math.round(value)
                    }

                    Label { text: "Slide sensitivity (step travel " + Math.round(backend.rightStepDistance * 100) + "%)"; color: theme.muted; font.pixelSize: 12 }
                    Slider {
                        Layout.fillWidth: true
                        from: 0.02; to: 0.14; stepSize: 0.005
                        value: backend.rightStepDistance
                        onMoved: backend.rightStepDistance = value
                    }

                    CheckBox {
                        text: "Invert direction"
                        checked: backend.rightInvert
                        onToggled: backend.rightInvert = checked
                    }
                    CheckBox {
                        text: "Also adjust external DDC monitors"
                        checked: backend.includeExternalDdc
                        onToggled: backend.includeExternalDdc = checked
                    }
                }
            }
        }

        // Top Edge — Media Playback
        Rectangle {
            Layout.fillWidth: true
            radius: theme.radius
            color: theme.surface
            border.color: theme.border
            border.width: 1
            implicitHeight: topCol.implicitHeight + 24

            ColumnLayout {
                id: topCol
                anchors.fill: parent
                anchors.margins: 14
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: "Top Edge — Media Playback (MPRIS)"
                        font.pixelSize: 14
                        font.bold: true
                        color: theme.foreground
                        Layout.fillWidth: true
                    }
                    Switch {
                        checked: backend.topEnabled
                        onToggled: backend.topEnabled = checked
                    }
                }

                GridLayout {
                    Layout.fillWidth: true
                    columns: 2
                    columnSpacing: 16
                    rowSpacing: 8
                    enabled: backend.topEnabled

                    Label { text: "Zone height (" + Math.round(backend.topZoneWidth * 100) + "%)"; color: theme.muted; font.pixelSize: 12 }
                    Slider {
                        Layout.fillWidth: true
                        from: 0.05; to: 0.25; stepSize: 0.01
                        value: backend.topZoneWidth
                        onMoved: backend.topZoneWidth = value
                    }

                    Label { text: "Swipe threshold (" + Math.round(backend.topThreshold * 100) + "%)"; color: theme.muted; font.pixelSize: 12 }
                    Slider {
                        Layout.fillWidth: true
                        from: 0.05; to: 0.28; stepSize: 0.01
                        value: backend.topThreshold
                        onMoved: backend.topThreshold = value
                    }

                    Label { text: "Short tap action"; color: theme.muted; font.pixelSize: 12 }
                    ComboBox {
                        Layout.fillWidth: true
                        model: backend.availableActions
                        currentIndex: Math.max(0, backend.availableActions.indexOf(backend.topActionTap))
                        onActivated: backend.topActionTap = currentText
                    }

                    CheckBox {
                        text: "Invert left / right skip"
                        checked: backend.topInvert
                        onToggled: backend.topInvert = checked
                    }
                    Item { Layout.fillWidth: true }
                }
            }
        }

        // Bottom Edge — Optional Workspace / Custom Action
        Rectangle {
            Layout.fillWidth: true
            radius: theme.radius
            color: theme.surface
            border.color: theme.border
            border.width: 1
            implicitHeight: bottomCol.implicitHeight + 24

            ColumnLayout {
                id: bottomCol
                anchors.fill: parent
                anchors.margins: 14
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: "Bottom Edge — Hyprland Workspaces (Optional)"
                        font.pixelSize: 14
                        font.bold: true
                        color: theme.foreground
                        Layout.fillWidth: true
                    }
                    Switch {
                        checked: backend.bottomEnabled
                        onToggled: backend.bottomEnabled = checked
                    }
                }

                GridLayout {
                    Layout.fillWidth: true
                    columns: 2
                    columnSpacing: 16
                    rowSpacing: 8
                    enabled: backend.bottomEnabled

                    Label { text: "Zone height (" + Math.round(backend.bottomZoneWidth * 100) + "%)"; color: theme.muted; font.pixelSize: 12 }
                    Slider {
                        Layout.fillWidth: true
                        from: 0.04; to: 0.25; stepSize: 0.01
                        value: backend.bottomZoneWidth
                        onMoved: backend.bottomZoneWidth = value
                    }

                    Label { text: "Swipe right / left actions"; color: theme.muted; font.pixelSize: 12 }
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        ComboBox {
                            Layout.fillWidth: true
                            model: backend.availableActions
                            currentIndex: Math.max(0, backend.availableActions.indexOf(backend.bottomActionIncrease))
                            onActivated: backend.bottomActionIncrease = currentText
                        }
                        ComboBox {
                            Layout.fillWidth: true
                            model: backend.availableActions
                            currentIndex: Math.max(0, backend.availableActions.indexOf(backend.bottomActionDecrease))
                            onActivated: backend.bottomActionDecrease = currentText
                        }
                    }
                }
            }
        }
    }
}
