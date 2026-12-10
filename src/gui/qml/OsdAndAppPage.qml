import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Item {
    id: root
    signal requestFactoryReset()
    signal requestAddAppRule()
    signal requestEditAppRule(int index, var rule)

    function edgeAccentColor(edge) {
        if (edge === "left") return theme.accent
        if (edge === "right") return theme.cyan
        if (edge === "top") return theme.success
        return theme.blue
    }

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth
        clip: true

        ColumnLayout {
            width: parent.width
            spacing: 14

            // OSD Settings Card
            Rectangle {
                Layout.fillWidth: true
                radius: theme.radius
                color: theme.surface
                border.color: Qt.rgba(theme.border.r, theme.border.g, theme.border.b, 0.7)
                border.width: 1
                implicitHeight: osdCol.implicitHeight + 28

                ColumnLayout {
                    id: osdCol
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 10

                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: "On-Screen Display (OSD)"
                            font.pixelSize: theme.textSize + 2
                            font.weight: Font.DemiBold
                            color: theme.foreground
                            Layout.fillWidth: true
                        }
                        OmarchyButton {
                            text: "Preview OSD"
                            onClicked: backend.testOsd()
                        }
                        Switch {
                            checked: backend.osdEnabled
                            onToggled: backend.osdEnabled = checked
                        }
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        columnSpacing: 18
                        rowSpacing: 8
                        enabled: backend.osdEnabled

                        Label { text: "OSD backend"; color: theme.muted; font.pixelSize: theme.textSize }
                        ComboBox {
                            Layout.fillWidth: true
                            model: ["auto", "omarchy", "wayland", "none"]
                            currentIndex: Math.max(0, model.indexOf(backend.osdBackend))
                            onActivated: backend.osdBackend = currentText
                        }

                        Label { text: "Overlay position (Wayland OSD)"; color: theme.muted; font.pixelSize: theme.textSize }
                        ComboBox {
                            Layout.fillWidth: true
                            model: ["bottom-center", "top-center", "top-right", "bottom-right"]
                            currentIndex: Math.max(0, model.indexOf(backend.osdPosition))
                            onActivated: backend.osdPosition = currentText
                        }

                        Label { text: "Overlay scale (" + Math.round(backend.osdScale * 100) + "%)"; color: theme.muted; font.pixelSize: theme.textSize }
                        Slider {
                            Layout.fillWidth: true
                            from: 0.75; to: 1.75; stepSize: 0.05
                            value: backend.osdScale
                            onMoved: backend.osdScale = value
                        }

                        Label { text: "Auto-dismiss (" + backend.osdDurationMs + " ms)"; color: theme.muted; font.pixelSize: theme.textSize }
                        Slider {
                            Layout.fillWidth: true
                            from: 400; to: 3000; stepSize: 100
                            value: backend.osdDurationMs
                            onMoved: backend.osdDurationMs = Math.round(value)
                        }
                    }
                }
            }

            // App-Specific Overrides Card
            Rectangle {
                Layout.fillWidth: true
                radius: theme.radius
                color: theme.surface
                border.color: Qt.rgba(theme.border.r, theme.border.g, theme.border.b, 0.7)
                border.width: 1
                implicitHeight: rulesCol.implicitHeight + 28

                ColumnLayout {
                    id: rulesCol
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 12

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            RowLayout {
                                spacing: 8
                                Label {
                                    text: "Application-Specific Overrides"
                                    font.pixelSize: theme.textSize + 2
                                    font.weight: Font.DemiBold
                                    color: theme.foreground
                                }
                                Rectangle {
                                    visible: backend.appRules.length > 0
                                    radius: 9
                                    color: Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.18)
                                    implicitWidth: countLbl.implicitWidth + 12
                                    implicitHeight: 18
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
                                text: "Automatically remap or disable an edge whenever a matching Hyprland window class is focused."
                                font.pixelSize: theme.textSize - 1
                                color: theme.muted
                                wrapMode: Text.Wrap
                                Layout.fillWidth: true
                            }
                        }
                        OmarchyButton {
                            variant: "primary"
                            text: "+ New Override"
                            onClicked: root.requestAddAppRule()
                        }
                    }

                    // Rich Empty State with One-Click Starter Templates
                    Rectangle {
                        visible: backend.appRules.length === 0
                        Layout.fillWidth: true
                        radius: Math.min(8, theme.radius)
                        color: theme.darkBackground
                        border.color: Qt.rgba(theme.border.r, theme.border.g, theme.border.b, 0.45)
                        border.width: 1
                        implicitHeight: emptyCol.implicitHeight + 24

                        ColumnLayout {
                            id: emptyCol
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 10

                            Label {
                                text: "No app overrides yet — add one from a quick template or create a custom rule:"
                                font.pixelSize: theme.textSize - 1
                                color: theme.muted
                                wrapMode: Text.Wrap
                                Layout.fillWidth: true
                            }

                            Flow {
                                Layout.fillWidth: true
                                spacing: 8

                                OmarchyButton {
                                    text: "+ Chrome: Top → Tabs"
                                    implicitHeight: 30
                                    onClicked: backend.applyAppRuleTemplate("chrome_tabs")
                                }
                                OmarchyButton {
                                    text: "+ Firefox: Top → Tabs"
                                    implicitHeight: 30
                                    onClicked: backend.applyAppRuleTemplate("firefox_tabs")
                                }
                                OmarchyButton {
                                    text: "+ Spotify: Top → Media"
                                    implicitHeight: 30
                                    onClicked: backend.applyAppRuleTemplate("spotify_media")
                                }
                                OmarchyButton {
                                    text: "+ Chrome: Bottom → History"
                                    implicitHeight: 30
                                    onClicked: backend.applyAppRuleTemplate("browser_history")
                                }
                            }
                        }
                    }

                    // Structured Rule Cards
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
                            border.color: Qt.rgba(theme.border.r, theme.border.g, theme.border.b, 0.55)
                            border.width: 1
                            implicitHeight: ruleCardRow.implicitHeight + 20

                            RowLayout {
                                id: ruleCardRow
                                anchors.fill: parent
                                anchors.leftMargin: 12
                                anchors.rightMargin: 10
                                anchors.topMargin: 10
                                anchors.bottomMargin: 10
                                spacing: 12

                                // Edge Pill Badge
                                Rectangle {
                                    Layout.preferredWidth: 62
                                    Layout.preferredHeight: 26
                                    radius: Math.min(6, theme.radius)
                                    color: Qt.rgba(ruleDelegate.edgeColor.r, ruleDelegate.edgeColor.g, ruleDelegate.edgeColor.b, 0.16)
                                    border.color: Qt.rgba(ruleDelegate.edgeColor.r, ruleDelegate.edgeColor.g, ruleDelegate.edgeColor.b, 0.65)
                                    border.width: 1

                                    Label {
                                        anchors.centerIn: parent
                                        text: ruleDelegate.modelData.edge.toUpperCase()
                                        font.pixelSize: 10
                                        font.bold: true
                                        font.letterSpacing: 0.5
                                        color: ruleDelegate.edgeColor
                                    }
                                }

                                // Class + Structured Action Pills
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 5

                                    Label {
                                        text: ruleDelegate.modelData.matchClass
                                        font.family: "monospace"
                                        font.pixelSize: theme.textSize + 1
                                        font.bold: true
                                        color: theme.foreground
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }

                                    Flow {
                                        Layout.fillWidth: true
                                        spacing: 6

                                        Rectangle {
                                            radius: 4
                                            color: Qt.rgba(theme.foreground.r, theme.foreground.g, theme.foreground.b, 0.06)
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
                                            color: Qt.rgba(theme.foreground.r, theme.foreground.g, theme.foreground.b, 0.06)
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

                                // Edit & Remove Actions
                                RowLayout {
                                    spacing: 6
                                    OmarchyButton {
                                        text: "Edit"
                                        implicitHeight: 30
                                        leftPadding: 10
                                        rightPadding: 10
                                        onClicked: root.requestEditAppRule(ruleDelegate.index, ruleDelegate.modelData)
                                    }
                                    OmarchyButton {
                                        variant: "danger"
                                        text: "Remove"
                                        implicitHeight: 30
                                        leftPadding: 10
                                        rightPadding: 10
                                        onClicked: backend.removeAppRule(ruleDelegate.index)
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // Hardware, Config & Reset Card
            Rectangle {
                Layout.fillWidth: true
                radius: theme.radius
                color: theme.surface
                border.color: Qt.rgba(theme.border.r, theme.border.g, theme.border.b, 0.7)
                border.width: 1
                implicitHeight: sysCol.implicitHeight + 28

                ColumnLayout {
                    id: sysCol
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 10

                    Label {
                        text: "Hardware, Config & Reset"
                        font.pixelSize: theme.textSize + 2
                        font.weight: Font.DemiBold
                        color: theme.foreground
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        columnSpacing: 18
                        rowSpacing: 8

                        Label { text: "Touchpad device"; color: theme.muted; font.pixelSize: theme.textSize }
                        ComboBox {
                            Layout.fillWidth: true
                            model: backend.detectedDevices
                            currentIndex: Math.max(0, backend.detectedDevices.indexOf(backend.selectedDevice))
                            onActivated: backend.selectedDevice = currentText
                        }

                        Label { text: "Log verbosity"; color: theme.muted; font.pixelSize: theme.textSize }
                        ComboBox {
                            Layout.fillWidth: true
                            model: ["error", "warn", "info", "debug", "trace"]
                            currentIndex: Math.max(0, model.indexOf(backend.logLevel))
                            onActivated: backend.logLevel = currentText
                        }

                        Label { text: "Media skip cooldown (" + backend.mediaCooldownMs + " ms)"; color: theme.muted; font.pixelSize: theme.textSize }
                        Slider {
                            Layout.fillWidth: true
                            from: 150; to: 1000; stepSize: 50
                            value: backend.mediaCooldownMs
                            onMoved: backend.mediaCooldownMs = Math.round(value)
                        }

                        CheckBox {
                            text: "Persistent dry-run mode (recognize gestures without executing actions)"
                            Layout.columnSpan: 2
                            checked: backend.dryRun
                            onToggled: backend.dryRun = checked
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 1
                        color: Qt.rgba(theme.border.r, theme.border.g, theme.border.b, 0.5)
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Label {
                            text: backend.configPath
                            font.pixelSize: theme.textSize - 1
                            font.family: "monospace"
                            color: theme.muted
                            elide: Text.ElideMiddle
                            Layout.fillWidth: true
                        }

                        OmarchyButton {
                            text: "Open Folder"
                            onClicked: backend.openConfigFolder()
                        }

                        OmarchyButton {
                            visible: backend.canUndoReset
                            text: "Undo Reset"
                            onClicked: backend.undoLastReset()
                        }

                        OmarchyButton {
                            variant: "danger"
                            text: "Factory Reset…"
                            onClicked: root.requestFactoryReset()
                        }
                    }
                }
            }
        }
    }
}
