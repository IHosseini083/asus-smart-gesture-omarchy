import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    signal openDiagnostics()
    signal requestResetEdge(string edge)

    property string selectedEdge: "left"

    readonly property bool narrowHero: scroll.availableWidth < 600
    readonly property bool narrowTabs: scroll.availableWidth < 560
    readonly property bool narrowForm: scroll.availableWidth < 500
    readonly property color hairline: theme.light ? Qt.rgba(0, 0, 0, 0.10) : Qt.rgba(1, 1, 1, 0.08)

    function edgeColorFor(id) {
        if (id === "left") return theme.accent
        if (id === "right") return theme.cyan
        if (id === "top") return theme.success
        return theme.blue
    }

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

            FirstRunBanner {
                Layout.fillWidth: true
                visible: backend.needsFirstRun
                onOpenDiagnostics: root.openDiagnostics()
            }

            // Hero Touchpad Overview + Master Controls + Quick Presets
            OmarchySectionCard {
                Layout.fillWidth: true
                implicitHeight: heroGrid.implicitHeight + 28

                GridLayout {
                    id: heroGrid
                    anchors.fill: parent
                    anchors.margins: 14
                    columns: root.narrowHero ? 1 : 2
                    columnSpacing: 18
                    rowSpacing: 14

                    TouchpadCanvas {
                        Layout.preferredWidth: root.narrowHero ? Math.min(320, scroll.availableWidth - 28) : 272
                        Layout.preferredHeight: root.narrowHero ? 156 : 182
                        Layout.alignment: root.narrowHero ? Qt.AlignHCenter : Qt.AlignVCenter
                        compact: true
                        interactiveSelect: true
                        selectedEdge: root.selectedEdge
                        onEdgeClicked: function(e) { root.selectedEdge = e }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.alignment: Qt.AlignVCenter
                        spacing: 12

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 10

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2

                                Label {
                                    text: "Edge Gestures"
                                    font.pixelSize: theme.textSize + 4
                                    font.weight: Font.DemiBold
                                    color: theme.foreground
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                }
                                Label {
                                    text: "Passive read-only edge sensing with zero cursor latency."
                                    font.pixelSize: theme.textSize - 1
                                    color: theme.muted
                                    wrapMode: Text.Wrap
                                    Layout.fillWidth: true
                                }
                            }

                            OmarchySwitch {
                                checked: backend.gesturesEnabled
                                onToggled: backend.gesturesEnabled = checked
                            }
                        }

                        // Quick Presets
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 6

                            Label {
                                text: "Quick presets"
                                font.pixelSize: theme.textSize - 1
                                font.weight: Font.Medium
                                color: theme.muted
                            }

                            Flow {
                                Layout.fillWidth: true
                                spacing: 8

                                OmarchyButton {
                                    compact: true
                                    text: "Balanced"
                                    onClicked: backend.applyPreset("balanced")
                                }
                                OmarchyButton {
                                    compact: true
                                    text: "Wide Comfort"
                                    onClicked: backend.applyPreset("comfort")
                                }
                                OmarchyButton {
                                    compact: true
                                    text: "Precision"
                                    onClicked: backend.applyPreset("precision")
                                }
                            }
                        }

                        // Safety Toggles
                        Flow {
                            Layout.fillWidth: true
                            spacing: 14

                            OmarchyCheckBox {
                                text: "Cancel on multi-touch"
                                checked: backend.cancelOnMultitouch
                                onToggled: backend.cancelOnMultitouch = checked
                            }
                            OmarchyCheckBox {
                                text: "Cancel on click"
                                checked: backend.cancelOnClick
                                onToggled: backend.cancelOnClick = checked
                            }
                        }
                    }
                }
            }

            // Adaptive Edge Selector (2x2 on narrow tiled windows, 4x1 on wide)
            GridLayout {
                Layout.fillWidth: true
                columns: root.narrowTabs ? 2 : 4
                columnSpacing: 8
                rowSpacing: 8

                Repeater {
                    model: [
                        { id: "left",   title: "Left",   role: "Volume",     on: backend.leftEnabled },
                        { id: "right",  title: "Right",  role: "Brightness", on: backend.rightEnabled },
                        { id: "top",    title: "Top",    role: "Media",      on: backend.topEnabled },
                        { id: "bottom", title: "Bottom", role: "Workspaces", on: backend.bottomEnabled }
                    ]

                    Button {
                        id: edgeTab
                        required property var modelData
                        readonly property bool selected: root.selectedEdge === modelData.id
                        readonly property color edgeCol: root.edgeColorFor(modelData.id)

                        Layout.fillWidth: true
                        Layout.preferredHeight: 48
                        topInset: 0
                        bottomInset: 0
                        leftInset: 0
                        rightInset: 0
                        topPadding: 0
                        bottomPadding: 0
                        leftPadding: 0
                        rightPadding: 0
                        hoverEnabled: true
                        flat: true

                        HoverHandler { cursorShape: Qt.PointingHandCursor }

                        background: Rectangle {
                            radius: Math.min(8, theme.radius)
                            color: edgeTab.selected
                                   ? Qt.rgba(edgeTab.edgeCol.r, edgeTab.edgeCol.g, edgeTab.edgeCol.b, theme.light ? 0.14 : 0.18)
                                   : (edgeTab.hovered
                                      ? (theme.light ? Qt.rgba(0, 0, 0, 0.05) : Qt.rgba(1, 1, 1, 0.07))
                                      : theme.surface)
                            border.width: edgeTab.visualFocus ? 2 : 1
                            border.color: edgeTab.visualFocus
                                          ? theme.accent
                                          : (edgeTab.selected
                                             ? Qt.rgba(edgeTab.edgeCol.r, edgeTab.edgeCol.g, edgeTab.edgeCol.b, 0.78)
                                             : root.hairline)
                            Behavior on color { ColorAnimation { duration: 100 } }
                            Behavior on border.color { ColorAnimation { duration: 100 } }
                        }

                        contentItem: RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 10
                            spacing: 9

                            Rectangle {
                                Layout.preferredWidth: 8
                                Layout.preferredHeight: 8
                                radius: 4
                                color: edgeTab.modelData.on ? edgeTab.edgeCol : theme.muted
                                opacity: edgeTab.modelData.on ? 1.0 : 0.45
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 1

                                Label {
                                    text: edgeTab.modelData.title
                                    font.pixelSize: theme.textSize
                                    font.weight: edgeTab.selected ? Font.DemiBold : Font.Medium
                                    color: theme.foreground
                                    opacity: edgeTab.modelData.on ? 1.0 : 0.65
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                }

                                Label {
                                    text: edgeTab.modelData.on ? edgeTab.modelData.role : "Off"
                                    font.pixelSize: theme.textSize - 2
                                    color: edgeTab.selected && edgeTab.modelData.on ? edgeTab.edgeCol : theme.muted
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                }
                            }
                        }

                        onClicked: root.selectedEdge = modelData.id
                    }
                }
            }

            // Focused Inspector Card for the Selected Edge
            OmarchySectionCard {
                id: inspectorCard
                Layout.fillWidth: true
                implicitHeight: edgeCol.implicitHeight + 30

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
                    anchors.margins: 15
                    spacing: 14

                    // Inspector Header
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2

                            Label {
                                text: {
                                    if (root.selectedEdge === "left") return "Left Edge: Volume Control"
                                    if (root.selectedEdge === "right") return "Right Edge: Display Brightness"
                                    if (root.selectedEdge === "top") return "Top Edge: Media Playback"
                                    return "Bottom Edge: Hyprland Workspaces"
                                }
                                font.pixelSize: theme.textSize + 2
                                font.weight: Font.DemiBold
                                color: theme.foreground
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                            Label {
                                text: "Active border: " + Math.round(inspectorCard.edgeWidth * 100) + "% (" +
                                      inspectorCard.edgeMm.toFixed(1) + " mm)"
                                font.pixelSize: theme.textSize - 1
                                font.family: "monospace"
                                color: theme.muted
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                        }

                        OmarchyButton {
                            compact: true
                            variant: "ghost"
                            iconName: "reset"
                            text: root.narrowForm ? "Reset" : "Reset Edge"
                            tooltipText: "Reset this edge to defaults"
                            onClicked: root.requestResetEdge(root.selectedEdge)
                        }

                        OmarchySwitch {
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
                        color: root.hairline
                    }

                    // Zone & Sensitivity Sliders
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 12
                        enabled: inspectorCard.edgeOn
                        opacity: enabled ? 1.0 : 0.55

                        OmarchySliderRow {
                            label: (root.selectedEdge === "top" || root.selectedEdge === "bottom")
                                   ? "Zone height"
                                   : "Zone width"
                            valueText: Math.round(inspectorCard.edgeWidth * 100) + "% · " +
                                       inspectorCard.edgeMm.toFixed(1) + " mm"
                            from: 0.04
                            to: 0.25
                            stepSize: 0.01
                            value: inspectorCard.edgeWidth
                            onMoved: function(v) {
                                if (root.selectedEdge === "left") backend.leftZoneWidth = v
                                else if (root.selectedEdge === "right") backend.rightZoneWidth = v
                                else if (root.selectedEdge === "top") backend.topZoneWidth = v
                                else backend.bottomZoneWidth = v
                            }
                        }

                        OmarchySliderRow {
                            label: (root.selectedEdge === "left" || root.selectedEdge === "right")
                                   ? "Slide travel per tick"
                                   : "Swipe trigger threshold"
                            valueText: Math.round((root.selectedEdge === "left" ? backend.leftStepDistance
                                                   : (root.selectedEdge === "right" ? backend.rightStepDistance
                                                   : (root.selectedEdge === "top" ? backend.topThreshold
                                                   : backend.bottomThreshold))) * 100) + "%"
                            from: (root.selectedEdge === "left" || root.selectedEdge === "right") ? 0.02 : 0.05
                            to: (root.selectedEdge === "left" || root.selectedEdge === "right") ? 0.14 : 0.28
                            stepSize: 0.005
                            value: {
                                if (root.selectedEdge === "left") return backend.leftStepDistance
                                if (root.selectedEdge === "right") return backend.rightStepDistance
                                if (root.selectedEdge === "top") return backend.topThreshold
                                return backend.bottomThreshold
                            }
                            onMoved: function(v) {
                                if (root.selectedEdge === "left") backend.leftStepDistance = v
                                else if (root.selectedEdge === "right") backend.rightStepDistance = v
                                else if (root.selectedEdge === "top") backend.topThreshold = v
                                else backend.bottomThreshold = v
                            }
                        }

                        // Left-specific: Volume Step + Max Volume Limit
                        GridLayout {
                            visible: root.selectedEdge === "left"
                            Layout.fillWidth: true
                            columns: root.narrowForm ? 1 : 2
                            columnSpacing: 16
                            rowSpacing: 10

                            OmarchySliderRow {
                                label: "Volume step"
                                valueText: backend.volumeStep + "%"
                                from: 1
                                to: 15
                                stepSize: 1
                                value: backend.volumeStep
                                onMoved: function(v) { backend.volumeStep = Math.round(v) }
                            }

                            RowLayout {
                                Layout.fillWidth: root.narrowForm
                                Layout.alignment: root.narrowForm ? Qt.AlignLeft : Qt.AlignBottom
                                spacing: 10

                                Label {
                                    text: "Max volume"
                                    font.pixelSize: theme.textSize
                                    color: theme.muted
                                    Layout.fillWidth: root.narrowForm
                                }

                                OmarchyStepper {
                                    from: 50
                                    to: 150
                                    stepSize: 5
                                    value: backend.volumeMax
                                    suffix: "%"
                                    onValueModified: function(v) { backend.volumeMax = v }
                                }
                            }
                        }

                        // Right-specific: Brightness Step + External DDC
                        ColumnLayout {
                            visible: root.selectedEdge === "right"
                            Layout.fillWidth: true
                            spacing: 10

                            OmarchySliderRow {
                                label: "Brightness step (floor " + backend.brightnessMin + "%)"
                                valueText: backend.brightnessStep + "%"
                                from: 1
                                to: 15
                                stepSize: 1
                                value: backend.brightnessStep
                                onMoved: function(v) { backend.brightnessStep = Math.round(v) }
                            }

                            OmarchyCheckBox {
                                Layout.fillWidth: true
                                text: "Control external monitors via DDC/CI"
                                checked: backend.includeExternalDdc
                                onToggled: backend.includeExternalDdc = checked
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 1
                            color: root.hairline
                            Layout.topMargin: 2
                        }

                        // Action Mappings (2-column on wide, 1-column stacked on narrow)
                        GridLayout {
                            Layout.fillWidth: true
                            columns: root.narrowForm ? 1 : 2
                            columnSpacing: 12
                            rowSpacing: 10

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 4
                                Label {
                                    text: (root.selectedEdge === "left" || root.selectedEdge === "right")
                                          ? "Slide up"
                                          : "Slide right"
                                    font.pixelSize: theme.textSize - 1
                                    color: theme.muted
                                }
                                OmarchyComboBox {
                                    Layout.fillWidth: true
                                    model: backend.availableActions
                                    displayMapper: function(v) { return backend.actionDisplayName(v) }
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
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 4
                                Label {
                                    text: (root.selectedEdge === "left" || root.selectedEdge === "right")
                                          ? "Slide down"
                                          : "Slide left"
                                    font.pixelSize: theme.textSize - 1
                                    color: theme.muted
                                }
                                OmarchyComboBox {
                                    Layout.fillWidth: true
                                    model: backend.availableActions
                                    displayMapper: function(v) { return backend.actionDisplayName(v) }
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

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 4
                                Label {
                                    text: "Quick edge tap"
                                    font.pixelSize: theme.textSize - 1
                                    color: theme.muted
                                }
                                OmarchyComboBox {
                                    Layout.fillWidth: true
                                    model: backend.availableActions
                                    displayMapper: function(v) { return backend.actionDisplayName(v) }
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
                            }

                            Item {
                                Layout.fillWidth: true
                                implicitHeight: invertCheck.implicitHeight + (root.narrowForm ? 0 : 20)

                                OmarchyCheckBox {
                                    id: invertCheck
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.bottom: parent.bottom
                                    anchors.bottomMargin: root.narrowForm ? 0 : 4
                                    text: "Invert slide direction"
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
}
