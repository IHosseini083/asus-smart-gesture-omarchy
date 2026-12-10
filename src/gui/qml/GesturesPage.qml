import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Item {
    id: root
    signal openDiagnostics()
    signal requestResetEdge(string edge)

    property string selectedEdge: "left"

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth
        clip: true

        ColumnLayout {
            width: parent.width
            spacing: 14

            FirstRunBanner {
                Layout.fillWidth: true
                visible: backend.needsFirstRun
                onOpenDiagnostics: root.openDiagnostics()
            }

            // Hero Touchpad Overview + Master Controls + Quick Presets
            Rectangle {
                Layout.fillWidth: true
                radius: theme.radius
                color: theme.surface
                border.color: Qt.rgba(theme.border.r, theme.border.g, theme.border.b, 0.7)
                border.width: 1
                implicitHeight: heroRow.implicitHeight + 28

                RowLayout {
                    id: heroRow
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 18

                    TouchpadCanvas {
                        Layout.preferredWidth: 280
                        Layout.preferredHeight: 192
                        compact: true
                        interactiveSelect: true
                        selectedEdge: root.selectedEdge
                        onEdgeClicked: function(e) { root.selectedEdge = e }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        RowLayout {
                            Layout.fillWidth: true
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2
                                Label {
                                    text: "Edge Gestures"
                                    font.pixelSize: theme.textSize + 4
                                    font.weight: Font.DemiBold
                                    color: theme.foreground
                                }
                                Label {
                                    text: "Passive read-only edge sensing — zero cursor latency."
                                    font.pixelSize: theme.textSize - 1
                                    color: theme.muted
                                    wrapMode: Text.Wrap
                                    Layout.fillWidth: true
                                }
                            }
                            Switch {
                                checked: backend.gesturesEnabled
                                onToggled: backend.gesturesEnabled = checked
                            }
                        }

                        // Quick Presets Row
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 6
                            Label {
                                text: "QUICK PRESETS"
                                font.pixelSize: theme.textSize - 2
                                font.weight: Font.DemiBold
                                font.letterSpacing: 0.8
                                color: theme.muted
                            }
                            RowLayout {
                                spacing: 8
                                OmarchyButton {
                                    text: "Balanced"
                                    onClicked: backend.applyPreset("balanced")
                                }
                                OmarchyButton {
                                    text: "Wide Comfort"
                                    onClicked: backend.applyPreset("comfort")
                                }
                                OmarchyButton {
                                    text: "Precision"
                                    onClicked: backend.applyPreset("precision")
                                }
                            }
                        }

                        // Safety Toggles
                        RowLayout {
                            spacing: 14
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

            // Segmented Edge Selector Strip
            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Repeater {
                    model: [
                        { id: "left",   label: "Left · Volume",     on: backend.leftEnabled },
                        { id: "right",  label: "Right · Brightness", on: backend.rightEnabled },
                        { id: "top",    label: "Top · Media",        on: backend.topEnabled },
                        { id: "bottom", label: "Bottom · Workspace", on: backend.bottomEnabled }
                    ]

                    OmarchyButton {
                        required property var modelData
                        Layout.fillWidth: true
                        active: root.selectedEdge === modelData.id
                        text: modelData.label + (modelData.on ? "" : " (Off)")
                        onClicked: root.selectedEdge = modelData.id
                    }
                }
            }

            // Focused Inspector Card for the Selected Edge
            Rectangle {
                id: inspectorCard
                Layout.fillWidth: true
                radius: theme.radius
                color: theme.surface
                border.color: Qt.rgba(theme.border.r, theme.border.g, theme.border.b, 0.7)
                border.width: 1
                implicitHeight: edgeCol.implicitHeight + 28

                readonly property bool isLeft: root.selectedEdge === "left"
                readonly property bool isRight: root.selectedEdge === "right"
                readonly property bool isTop: root.selectedEdge === "top"
                readonly property bool isBottom: root.selectedEdge === "bottom"
                readonly property bool edgeOn: isLeft ? backend.leftEnabled : (isRight ? backend.rightEnabled : (isTop ? backend.topEnabled : backend.bottomEnabled))
                readonly property double edgeWidth: isLeft ? backend.leftZoneWidth : (isRight ? backend.rightZoneWidth : (isTop ? backend.topZoneWidth : backend.bottomZoneWidth))
                readonly property double edgeMm: backend.zoneWidthMm(root.selectedEdge)

                ColumnLayout {
                    id: edgeCol
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 12

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        ColumnLayout {
                            spacing: 2
                            Label {
                                text: {
                                    if (root.selectedEdge === "left") return "Left Edge — Volume Control"
                                    if (root.selectedEdge === "right") return "Right Edge — Display Brightness"
                                    if (root.selectedEdge === "top") return "Top Edge — Media Playback (MPRIS)"
                                    return "Bottom Edge — Hyprland Workspaces"
                                }
                                font.pixelSize: theme.textSize + 2
                                font.weight: Font.DemiBold
                                color: theme.foreground
                            }
                            Label {
                                text: "Active border: " + Math.round(inspectorCard.edgeWidth * 100) + "% (" +
                                      inspectorCard.edgeMm.toFixed(1) + " mm)"
                                font.pixelSize: theme.textSize - 1
                                font.family: "monospace"
                                color: theme.muted
                            }
                        }

                        Item { Layout.fillWidth: true }

                        OmarchyButton {
                            variant: "ghost"
                            text: "Reset Edge"
                            onClicked: root.requestResetEdge(root.selectedEdge)
                        }

                        Switch {
                            checked: inspectorCard.edgeOn
                            onToggled: {
                                if (root.selectedEdge === "left") backend.leftEnabled = checked
                                else if (root.selectedEdge === "right") backend.rightEnabled = checked
                                else if (root.selectedEdge === "top") backend.topEnabled = checked
                                else backend.bottomEnabled = checked
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 1
                        color: Qt.rgba(theme.border.r, theme.border.g, theme.border.b, 0.5)
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        columnSpacing: 18
                        rowSpacing: 10
                        enabled: inspectorCard.edgeOn

                        Label {
                            text: (root.selectedEdge === "top" || root.selectedEdge === "bottom")
                                  ? "Zone height (" + Math.round(inspectorCard.edgeWidth * 100) + "% · " +
                                    inspectorCard.edgeMm.toFixed(1) + " mm)"
                                  : "Zone width (" + Math.round(inspectorCard.edgeWidth * 100) + "% · " +
                                    inspectorCard.edgeMm.toFixed(1) + " mm)"
                            color: theme.muted
                            font.pixelSize: theme.textSize
                        }
                        Slider {
                            Layout.fillWidth: true
                            from: 0.04; to: 0.25; stepSize: 0.01
                            value: inspectorCard.edgeWidth
                            onMoved: {
                                if (root.selectedEdge === "left") backend.leftZoneWidth = value
                                else if (root.selectedEdge === "right") backend.rightZoneWidth = value
                                else if (root.selectedEdge === "top") backend.topZoneWidth = value
                                else backend.bottomZoneWidth = value
                            }
                        }

                        // Step distance (Left/Right) OR Swipe threshold (Top/Bottom)
                        Label {
                            text: (root.selectedEdge === "left" || root.selectedEdge === "right")
                                  ? "Slide travel per tick (" + Math.round((root.selectedEdge === "left" ? backend.leftStepDistance : backend.rightStepDistance) * 100) + "%)"
                                  : "Swipe trigger threshold (" + Math.round((root.selectedEdge === "top" ? backend.topThreshold : backend.bottomThreshold) * 100) + "%)"
                            color: theme.muted
                            font.pixelSize: theme.textSize
                        }
                        Slider {
                            Layout.fillWidth: true
                            from: (root.selectedEdge === "left" || root.selectedEdge === "right") ? 0.02 : 0.05
                            to: (root.selectedEdge === "left" || root.selectedEdge === "right") ? 0.14 : 0.28
                            stepSize: 0.005
                            value: {
                                if (root.selectedEdge === "left") return backend.leftStepDistance
                                if (root.selectedEdge === "right") return backend.rightStepDistance
                                if (root.selectedEdge === "top") return backend.topThreshold
                                return backend.bottomThreshold
                            }
                            onMoved: {
                                if (root.selectedEdge === "left") backend.leftStepDistance = value
                                else if (root.selectedEdge === "right") backend.rightStepDistance = value
                                else if (root.selectedEdge === "top") backend.topThreshold = value
                                else backend.bottomThreshold = value
                            }
                        }

                        // Left-specific Volume Step + Max
                        Label {
                            visible: root.selectedEdge === "left"
                            text: "Volume step (" + backend.volumeStep + "% · max " + backend.volumeMax + "%)"
                            color: theme.muted
                            font.pixelSize: theme.textSize
                        }
                        RowLayout {
                            visible: root.selectedEdge === "left"
                            Layout.fillWidth: true
                            spacing: 10
                            Slider {
                                Layout.fillWidth: true
                                from: 1; to: 15; stepSize: 1
                                value: backend.volumeStep
                                onMoved: backend.volumeStep = Math.round(value)
                            }
                            SpinBox {
                                from: 50; to: 150; stepSize: 5
                                value: backend.volumeMax
                                onValueModified: backend.volumeMax = value
                            }
                        }

                        // Right-specific Brightness Step + External DDC
                        Label {
                            visible: root.selectedEdge === "right"
                            text: "Brightness step (" + backend.brightnessStep + "% · floor " + backend.brightnessMin + "%)"
                            color: theme.muted
                            font.pixelSize: theme.textSize
                        }
                        RowLayout {
                            visible: root.selectedEdge === "right"
                            Layout.fillWidth: true
                            spacing: 10
                            Slider {
                                Layout.fillWidth: true
                                from: 1; to: 15; stepSize: 1
                                value: backend.brightnessStep
                                onMoved: backend.brightnessStep = Math.round(value)
                            }
                            CheckBox {
                                text: "DDC external"
                                checked: backend.includeExternalDdc
                                onToggled: backend.includeExternalDdc = checked
                            }
                        }

                        // Action Mappings
                        Label {
                            text: (root.selectedEdge === "left" || root.selectedEdge === "right")
                                  ? "Slide up / slide down"
                                  : "Slide right / slide left"
                            color: theme.muted
                            font.pixelSize: theme.textSize
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8
                            ComboBox {
                                Layout.fillWidth: true
                                model: backend.availableActions
                                currentIndex: {
                                    var a = root.selectedEdge === "left" ? backend.leftActionIncrease
                                            : (root.selectedEdge === "right" ? backend.rightActionIncrease
                                            : (root.selectedEdge === "top" ? backend.topActionIncrease : backend.bottomActionIncrease))
                                    return Math.max(0, backend.availableActions.indexOf(a))
                                }
                                onActivated: {
                                    if (root.selectedEdge === "left") backend.leftActionIncrease = currentText
                                    else if (root.selectedEdge === "right") backend.rightActionIncrease = currentText
                                    else if (root.selectedEdge === "top") backend.topActionIncrease = currentText
                                    else backend.bottomActionIncrease = currentText
                                }
                            }
                            ComboBox {
                                Layout.fillWidth: true
                                model: backend.availableActions
                                currentIndex: {
                                    var a = root.selectedEdge === "left" ? backend.leftActionDecrease
                                            : (root.selectedEdge === "right" ? backend.rightActionDecrease
                                            : (root.selectedEdge === "top" ? backend.topActionDecrease : backend.bottomActionDecrease))
                                    return Math.max(0, backend.availableActions.indexOf(a))
                                }
                                onActivated: {
                                    if (root.selectedEdge === "left") backend.leftActionDecrease = currentText
                                    else if (root.selectedEdge === "right") backend.rightActionDecrease = currentText
                                    else if (root.selectedEdge === "top") backend.topActionDecrease = currentText
                                    else backend.bottomActionDecrease = currentText
                                }
                            }
                        }

                        Label {
                            text: "Quick edge tap"
                            color: theme.muted
                            font.pixelSize: theme.textSize
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 12
                            ComboBox {
                                Layout.fillWidth: true
                                model: backend.availableActions
                                currentIndex: {
                                    var a = root.selectedEdge === "left" ? backend.leftActionTap
                                            : (root.selectedEdge === "right" ? backend.rightActionTap
                                            : (root.selectedEdge === "top" ? backend.topActionTap : backend.bottomActionTap))
                                    return Math.max(0, backend.availableActions.indexOf(a))
                                }
                                onActivated: {
                                    if (root.selectedEdge === "left") backend.leftActionTap = currentText
                                    else if (root.selectedEdge === "right") backend.rightActionTap = currentText
                                    else if (root.selectedEdge === "top") backend.topActionTap = currentText
                                    else backend.bottomActionTap = currentText
                                }
                            }
                            CheckBox {
                                text: "Invert direction"
                                checked: root.selectedEdge === "left" ? backend.leftInvert
                                         : (root.selectedEdge === "right" ? backend.rightInvert
                                         : (root.selectedEdge === "top" ? backend.topInvert : backend.bottomInvert))
                                onToggled: {
                                    if (root.selectedEdge === "left") backend.leftInvert = checked
                                    else if (root.selectedEdge === "right") backend.rightInvert = checked
                                    else if (root.selectedEdge === "top") backend.topInvert = checked
                                    else backend.bottomInvert = checked
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
