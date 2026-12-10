import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    signal requestFactoryReset()
    signal requestAddAppRule()
    signal requestEditAppRule(int index, var rule)

    readonly property bool narrowForm: scroll.availableWidth < 500
    readonly property bool ultraNarrow: scroll.availableWidth < 430
    readonly property color hairline: theme.light ? Qt.rgba(0, 0, 0, 0.10) : Qt.rgba(1, 1, 1, 0.08)

    function edgeAccentColor(edge) {
        if (edge === "left") return theme.accent
        if (edge === "right") return theme.cyan
        if (edge === "top") return theme.success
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

            // OSD Settings Card
            OmarchySectionCard {
                Layout.fillWidth: true
                implicitHeight: osdCol.implicitHeight + 30

                ColumnLayout {
                    id: osdCol
                    anchors.fill: parent
                    anchors.margins: 15
                    spacing: 12

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Label {
                            text: "On-Screen Display (OSD)"
                            font.pixelSize: theme.textSize + 2
                            font.weight: Font.DemiBold
                            color: theme.foreground
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                        OmarchyButton {
                            compact: true
                            text: root.ultraNarrow ? "Preview" : "Preview OSD"
                            onClicked: backend.testOsd()
                        }
                        OmarchySwitch {
                            checked: backend.osdEnabled
                            onToggled: backend.osdEnabled = checked
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 12
                        enabled: backend.osdEnabled
                        opacity: enabled ? 1.0 : 0.55

                        GridLayout {
                            Layout.fillWidth: true
                            columns: root.narrowForm ? 1 : 2
                            columnSpacing: 12
                            rowSpacing: 10

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 4
                                Label { text: "OSD backend"; color: theme.muted; font.pixelSize: theme.textSize - 1 }
                                OmarchyComboBox {
                                    Layout.fillWidth: true
                                    model: ["auto", "omarchy", "wayland", "none"]
                                    currentIndex: Math.max(0, model.indexOf(backend.osdBackend))
                                    onActivated: backend.osdBackend = currentText
                                }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 4
                                Label { text: "Overlay position (Wayland OSD)"; color: theme.muted; font.pixelSize: theme.textSize - 1 }
                                OmarchyComboBox {
                                    Layout.fillWidth: true
                                    model: ["bottom-center", "top-center", "top-right", "bottom-right"]
                                    currentIndex: Math.max(0, model.indexOf(backend.osdPosition))
                                    onActivated: backend.osdPosition = currentText
                                }
                            }
                        }

                        OmarchySliderRow {
                            label: "Overlay scale"
                            valueText: Math.round(backend.osdScale * 100) + "%"
                            from: 0.75
                            to: 1.75
                            stepSize: 0.05
                            value: backend.osdScale
                            onMoved: function(v) { backend.osdScale = v }
                        }

                        OmarchySliderRow {
                            label: "Auto-dismiss delay"
                            valueText: backend.osdDurationMs + " ms"
                            from: 400
                            to: 3000
                            stepSize: 100
                            value: backend.osdDurationMs
                            onMoved: function(v) { backend.osdDurationMs = Math.round(v) }
                        }
                    }
                }
            }

            // App-Specific Overrides Card
            OmarchySectionCard {
                Layout.fillWidth: true
                implicitHeight: rulesCol.implicitHeight + 30

                ColumnLayout {
                    id: rulesCol
                    anchors.fill: parent
                    anchors.margins: 15
                    spacing: 12

                    GridLayout {
                        Layout.fillWidth: true
                        columns: root.narrowForm ? 1 : 2
                        columnSpacing: 12
                        rowSpacing: 10

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2

                            RowLayout {
                                spacing: 8
                                Label {
                                    text: "Application Overrides"
                                    font.pixelSize: theme.textSize + 2
                                    font.weight: Font.DemiBold
                                    color: theme.foreground
                                }
                                Rectangle {
                                    visible: backend.appRules.length > 0
                                    radius: 9
                                    color: Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.16)
                                    implicitWidth: countLbl.implicitWidth + 12
                                    implicitHeight: 19
                                    Label {
                                        id: countLbl
                                        anchors.centerIn: parent
                                        text: backend.appRules.length
                                        font.pixelSize: 10
                                        font.bold: true
                                        color: theme.accent
                                    }
                                }
                            }
                            Label {
                                text: "Remap or disable an edge whenever a matching Hyprland window class is focused."
                                font.pixelSize: theme.textSize - 1
                                color: theme.muted
                                wrapMode: Text.Wrap
                                Layout.fillWidth: true
                            }
                        }

                        OmarchyButton {
                            variant: "primary"
                            iconName: "plus"
                            text: "New Override"
                            Layout.alignment: root.narrowForm ? Qt.AlignLeft : Qt.AlignRight | Qt.AlignVCenter
                            onClicked: root.requestAddAppRule()
                        }
                    }

                    // Rich Empty State with One-Click Starter Templates
                    Rectangle {
                        visible: backend.appRules.length === 0
                        Layout.fillWidth: true
                        radius: Math.min(8, theme.radius)
                        color: theme.darkBackground
                        border.color: root.hairline
                        border.width: 1
                        implicitHeight: emptyCol.implicitHeight + 24

                        ColumnLayout {
                            id: emptyCol
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 10

                            Label {
                                text: "No app overrides yet. Start from a template or create a custom rule:"
                                font.pixelSize: theme.textSize - 1
                                color: theme.muted
                                wrapMode: Text.Wrap
                                Layout.fillWidth: true
                            }

                            Flow {
                                Layout.fillWidth: true
                                spacing: 8

                                OmarchyButton {
                                    compact: true
                                    iconName: "plus"
                                    text: "Chrome: Top → Tabs"
                                    onClicked: backend.applyAppRuleTemplate("chrome_tabs")
                                }
                                OmarchyButton {
                                    compact: true
                                    iconName: "plus"
                                    text: "Firefox: Top → Tabs"
                                    onClicked: backend.applyAppRuleTemplate("firefox_tabs")
                                }
                                OmarchyButton {
                                    compact: true
                                    iconName: "plus"
                                    text: "Spotify: Top → Media"
                                    onClicked: backend.applyAppRuleTemplate("spotify_media")
                                }
                                OmarchyButton {
                                    compact: true
                                    iconName: "plus"
                                    text: "Chrome: Bottom → History"
                                    onClicked: backend.applyAppRuleTemplate("browser_history")
                                }
                            }
                        }
                    }

                    // Structured Rule Cards (stacked cleanly so actions never crush pills)
                    Repeater {
                        model: backend.appRules

                        Rectangle {
                            id: ruleDelegate
                            required property int index
                            required property var modelData
                            readonly property color edgeColor: root.edgeAccentColor(modelData.edge)
                            readonly property bool vert: modelData.edge === "left" || modelData.edge === "right"

                            Layout.fillWidth: true
                            radius: Math.min(8, theme.radius)
                            color: theme.darkBackground
                            border.color: root.hairline
                            border.width: 1
                            implicitHeight: ruleCardCol.implicitHeight + 22

                            ColumnLayout {
                                id: ruleCardCol
                                anchors.fill: parent
                                anchors.margins: 11
                                spacing: 8

                                // Top Row: Edge Badge + Window Class + Edit/Remove
                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 8

                                    Rectangle {
                                        Layout.preferredWidth: 58
                                        Layout.preferredHeight: 24
                                        radius: Math.min(6, theme.radius)
                                        color: Qt.rgba(ruleDelegate.edgeColor.r, ruleDelegate.edgeColor.g, ruleDelegate.edgeColor.b, 0.16)
                                        border.color: Qt.rgba(ruleDelegate.edgeColor.r, ruleDelegate.edgeColor.g, ruleDelegate.edgeColor.b, 0.60)
                                        border.width: 1

                                        Label {
                                            anchors.centerIn: parent
                                            text: ruleDelegate.modelData.edge.toUpperCase()
                                            font.pixelSize: 10
                                            font.bold: true
                                            font.letterSpacing: 0.4
                                            color: ruleDelegate.edgeColor
                                        }
                                    }

                                    Label {
                                        text: ruleDelegate.modelData.matchClass
                                        font.family: "monospace"
                                        font.pixelSize: theme.textSize + 1
                                        font.bold: true
                                        color: theme.foreground
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }

                                    OmarchyButton {
                                        compact: true
                                        variant: "secondary"
                                        iconOnly: root.ultraNarrow
                                        iconName: "edit"
                                        text: "Edit"
                                        tooltipText: "Edit override"
                                        onClicked: root.requestEditAppRule(ruleDelegate.index, ruleDelegate.modelData)
                                    }

                                    OmarchyButton {
                                        compact: true
                                        variant: "danger"
                                        iconOnly: root.ultraNarrow
                                        iconName: "close"
                                        text: "Remove"
                                        tooltipText: "Remove override"
                                        onClicked: backend.removeAppRule(ruleDelegate.index)
                                    }
                                }

                                // Bottom Row: Action Mapping Pills
                                Flow {
                                    Layout.fillWidth: true
                                    spacing: 6

                                    Rectangle {
                                        radius: 4
                                        color: theme.light ? Qt.rgba(0, 0, 0, 0.055) : Qt.rgba(1, 1, 1, 0.06)
                                        implicitWidth: incPill.implicitWidth + 12
                                        implicitHeight: 22
                                        Label {
                                            id: incPill
                                            anchors.centerIn: parent
                                            text: (ruleDelegate.vert ? "↑ " : "→ ") +
                                                  backend.actionDisplayName(ruleDelegate.modelData.actionIncrease)
                                            font.pixelSize: theme.textSize - 2
                                            color: theme.foreground
                                        }
                                    }

                                    Rectangle {
                                        radius: 4
                                        color: theme.light ? Qt.rgba(0, 0, 0, 0.055) : Qt.rgba(1, 1, 1, 0.06)
                                        implicitWidth: decPill.implicitWidth + 12
                                        implicitHeight: 22
                                        Label {
                                            id: decPill
                                            anchors.centerIn: parent
                                            text: (ruleDelegate.vert ? "↓ " : "← ") +
                                                  backend.actionDisplayName(ruleDelegate.modelData.actionDecrease)
                                            font.pixelSize: theme.textSize - 2
                                            color: theme.foreground
                                        }
                                    }

                                    Rectangle {
                                        visible: ruleDelegate.modelData.actionTap !== "" &&
                                                 ruleDelegate.modelData.actionTap !== "none"
                                        radius: 4
                                        color: Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.14)
                                        implicitWidth: tapPill.implicitWidth + 12
                                        implicitHeight: 22
                                        Label {
                                            id: tapPill
                                            anchors.centerIn: parent
                                            text: "Tap: " + backend.actionDisplayName(ruleDelegate.modelData.actionTap)
                                            font.pixelSize: theme.textSize - 2
                                            color: theme.accent
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // Hardware, Config & Reset Card
            OmarchySectionCard {
                Layout.fillWidth: true
                implicitHeight: sysCol.implicitHeight + 30

                ColumnLayout {
                    id: sysCol
                    anchors.fill: parent
                    anchors.margins: 15
                    spacing: 12

                    Label {
                        text: "Hardware, Config & Reset"
                        font.pixelSize: theme.textSize + 2
                        font.weight: Font.DemiBold
                        color: theme.foreground
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: root.narrowForm ? 1 : 2
                        columnSpacing: 12
                        rowSpacing: 10

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 4
                            Label { text: "Touchpad device"; color: theme.muted; font.pixelSize: theme.textSize - 1 }
                            OmarchyComboBox {
                                Layout.fillWidth: true
                                model: backend.detectedDevices
                                currentIndex: Math.max(0, backend.detectedDevices.indexOf(backend.selectedDevice))
                                onActivated: backend.selectedDevice = currentText
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 4
                            Label { text: "Log verbosity"; color: theme.muted; font.pixelSize: theme.textSize - 1 }
                            OmarchyComboBox {
                                Layout.fillWidth: true
                                model: ["error", "warn", "info", "debug", "trace"]
                                currentIndex: Math.max(0, model.indexOf(backend.logLevel))
                                onActivated: backend.logLevel = currentText
                            }
                        }
                    }

                    OmarchySliderRow {
                        label: "Media skip cooldown"
                        valueText: backend.mediaCooldownMs + " ms"
                        from: 150
                        to: 1000
                        stepSize: 50
                        value: backend.mediaCooldownMs
                        onMoved: function(v) { backend.mediaCooldownMs = Math.round(v) }
                    }

                    OmarchyCheckBox {
                        Layout.fillWidth: true
                        text: "Persistent dry-run mode (recognize gestures without executing actions)"
                        checked: backend.dryRun
                        onToggled: backend.dryRun = checked
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 1
                        color: root.hairline
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Rectangle {
                            Layout.fillWidth: true
                            radius: Math.min(6, theme.radius)
                            color: theme.darkBackground
                            border.color: root.hairline
                            border.width: 1
                            implicitHeight: 30

                            Label {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 10
                                verticalAlignment: Text.AlignVCenter
                                text: backend.configPath
                                font.pixelSize: theme.textSize - 1
                                font.family: "monospace"
                                color: theme.muted
                                elide: Text.ElideMiddle
                            }
                        }

                        Flow {
                            Layout.fillWidth: true
                            spacing: 8

                            OmarchyButton {
                                compact: true
                                iconName: "folder"
                                text: "Open Folder"
                                onClicked: backend.openConfigFolder()
                            }

                            OmarchyButton {
                                visible: backend.canUndoReset
                                compact: true
                                iconName: "undo"
                                text: "Undo Reset"
                                onClicked: backend.undoLastReset()
                            }

                            OmarchyButton {
                                compact: true
                                variant: "danger"
                                iconName: "reset"
                                text: "Factory Reset…"
                                onClicked: root.requestFactoryReset()
                            }
                        }
                    }
                }
            }
        }
    }
}
