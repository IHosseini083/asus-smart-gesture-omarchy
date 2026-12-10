import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Item {
    id: root
    signal requestFactoryReset()
    signal requestAddAppRule()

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
                    spacing: 10

                    RowLayout {
                        Layout.fillWidth: true
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Label {
                                text: "Application-Specific Overrides"
                                font.pixelSize: theme.textSize + 2
                                font.weight: Font.DemiBold
                                color: theme.foreground
                            }
                            Label {
                                text: "Override edge actions automatically when a matching Hyprland window class is focused."
                                font.pixelSize: theme.textSize - 1
                                color: theme.muted
                                wrapMode: Text.Wrap
                                Layout.fillWidth: true
                            }
                        }
                        OmarchyButton {
                            variant: "primary"
                            text: "+ Add Rule"
                            onClicked: root.requestAddAppRule()
                        }
                    }

                    Label {
                        visible: backend.appRules.length === 0
                        text: "No app-specific rules configured yet. Default edge gestures apply globally."
                        font.pixelSize: theme.textSize - 1
                        color: theme.muted
                    }

                    Repeater {
                        model: backend.appRules

                        Rectangle {
                            id: ruleDelegate
                            required property int index
                            required property var modelData
                            Layout.fillWidth: true
                            radius: Math.min(6, theme.radius)
                            color: theme.darkBackground
                            border.color: Qt.rgba(theme.border.r, theme.border.g, theme.border.b, 0.5)
                            border.width: 1
                            implicitHeight: ruleRow.implicitHeight + 14

                            RowLayout {
                                id: ruleRow
                                anchors.fill: parent
                                anchors.leftMargin: 12
                                anchors.rightMargin: 8
                                spacing: 10

                                Label {
                                    text: ruleDelegate.modelData.matchClass
                                    font.family: "monospace"
                                    font.bold: true
                                    color: theme.accent
                                }
                                Label {
                                    text: ruleDelegate.modelData.edge.toUpperCase() + " → " +
                                          ruleDelegate.modelData.actionIncrease + " / " + ruleDelegate.modelData.actionDecrease
                                    font.pixelSize: theme.textSize - 1
                                    color: theme.foreground
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                }
                                OmarchyButton {
                                    variant: "danger"
                                    text: "Remove"
                                    implicitHeight: 28
                                    onClicked: backend.removeAppRule(ruleDelegate.index)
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
