import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Dialog {
    id: dlg
    anchors.centerIn: Overlay.overlay
    modal: true
    focus: true
    padding: 18

    property int editingIndex: -1
    property string selectedEdge: "top"
    property int maxDialogHeight: 540

    readonly property bool isEditing: editingIndex >= 0
    readonly property bool isVerticalEdge: selectedEdge === "left" || selectedEdge === "right"
    readonly property bool narrowLayout: width < 420

    title: isEditing ? "Edit Application Override" : "New Application Override"
    Material.roundedScale: theme.radius

    background: Rectangle {
        color: theme.surface
        border.color: theme.border
        border.width: 1
        radius: theme.radius
    }

    function openForCreate() {
        editingIndex = -1
        classField.text = ""
        selectedEdge = "top"
        incCombo.editText = "shortcut:CTRL,Tab"
        decCombo.editText = "shortcut:CTRL SHIFT,Tab"
        tapCombo.editText = "none"
        backend.refreshOpenWindows()
        open()
        classField.forceActiveFocus()
    }

    function openForEdit(index, rule) {
        editingIndex = index
        classField.text = rule.matchClass
        selectedEdge = rule.edge
        incCombo.editText = rule.actionIncrease
        decCombo.editText = rule.actionDecrease
        tapCombo.editText = rule.actionTap
        backend.refreshOpenWindows()
        open()
        classField.forceActiveFocus()
    }

    function applyActionPreset(incAct, decAct, tapAct) {
        incCombo.editText = incAct
        decCombo.editText = decAct
        tapCombo.editText = tapAct
    }

    ColumnLayout {
        width: parent.width
        spacing: 12

        ScrollView {
            id: dlgScroll
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(dlgBody.implicitHeight, Math.max(220, dlg.maxDialogHeight - 96))
            contentWidth: availableWidth
            clip: true
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            ScrollBar.vertical: OmarchyScrollBar {}

            ColumnLayout {
                id: dlgBody
                width: dlgScroll.availableWidth - (dlgScroll.ScrollBar.vertical.size < 1.0 ? 8 : 0)
                spacing: 14

                // Section 1: Target Window Class + Open Hyprland Window Picker
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: "Target application (Hyprland window class)"
                            font.pixelSize: theme.textSize - 1
                            font.weight: Font.DemiBold
                            color: theme.muted
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                        OmarchyButton {
                            compact: true
                            variant: "ghost"
                            iconName: "refresh"
                            text: "Refresh"
                            implicitHeight: 26
                            onClicked: backend.refreshOpenWindows()
                        }
                    }

                    TextField {
                        id: classField
                        Layout.fillWidth: true
                        placeholderText: "Substring match, e.g. chrome, firefox, spotify, mpv"
                        selectByMouse: true
                        font.pixelSize: theme.textSize
                    }

                    // Live Open Hyprland Windows Chips
                    Flow {
                        visible: backend.openWindowClasses.length > 0
                        Layout.fillWidth: true
                        spacing: 6

                        Label {
                            text: "Open:"
                            font.pixelSize: theme.textSize - 2
                            color: theme.muted
                            height: 26
                            verticalAlignment: Text.AlignVCenter
                        }

                        Repeater {
                            model: backend.openWindowClasses

                            OmarchyButton {
                                required property string modelData
                                compact: true
                                text: modelData
                                active: classField.text.trim().toLowerCase() === modelData.toLowerCase()
                                implicitHeight: 26
                                onClicked: classField.text = modelData
                            }
                        }
                    }
                }

                // Section 2: Segmented Edge Selector
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    Label {
                        text: "Touchpad edge"
                        font.pixelSize: theme.textSize - 1
                        font.weight: Font.DemiBold
                        color: theme.muted
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: dlg.narrowLayout ? 2 : 4
                        columnSpacing: 6
                        rowSpacing: 6

                        Repeater {
                            model: [
                                { id: "left",   label: "Left" },
                                { id: "right",  label: "Right" },
                                { id: "top",    label: "Top" },
                                { id: "bottom", label: "Bottom" }
                            ]

                            OmarchyButton {
                                required property var modelData
                                Layout.fillWidth: true
                                compact: true
                                active: dlg.selectedEdge === modelData.id
                                text: modelData.label
                                onClicked: dlg.selectedEdge = modelData.id
                            }
                        }
                    }
                }

                // Section 3: Quick Action Templates + Editable Action Fields
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    Label {
                        text: "Action presets"
                        font.pixelSize: theme.textSize - 1
                        font.weight: Font.DemiBold
                        color: theme.muted
                    }

                    Flow {
                        Layout.fillWidth: true
                        spacing: 6

                        OmarchyButton {
                            compact: true
                            text: "Browser Tabs"
                            onClicked: dlg.applyActionPreset("shortcut:CTRL,Tab", "shortcut:CTRL SHIFT,Tab", "none")
                        }
                        OmarchyButton {
                            compact: true
                            text: "Back / Forward"
                            onClicked: dlg.applyActionPreset("shortcut:ALT,Right", "shortcut:ALT,Left", "none")
                        }
                        OmarchyButton {
                            compact: true
                            text: "Zoom In / Out"
                            onClicked: dlg.applyActionPreset("shortcut:CTRL,plus", "shortcut:CTRL,minus", "none")
                        }
                        OmarchyButton {
                            compact: true
                            text: "Media"
                            onClicked: dlg.applyActionPreset("media_next", "media_previous", "media_play_pause")
                        }
                        OmarchyButton {
                            compact: true
                            text: "Workspaces"
                            onClicked: dlg.applyActionPreset("workspace_next", "workspace_prev", "none")
                        }
                        OmarchyButton {
                            compact: true
                            text: "Disable Edge"
                            onClicked: dlg.applyActionPreset("none", "none", "none")
                        }
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: dlg.narrowLayout ? 1 : 2
                        columnSpacing: 12
                        rowSpacing: 8

                        Label {
                            text: dlg.isVerticalEdge ? "Slide Up" : "Slide Right"
                            color: theme.muted
                            font.pixelSize: theme.textSize
                        }
                        OmarchyComboBox {
                            id: incCombo
                            Layout.fillWidth: true
                            editable: true
                            model: backend.ruleActionOptions
                        }

                        Label {
                            text: dlg.isVerticalEdge ? "Slide Down" : "Slide Left"
                            color: theme.muted
                            font.pixelSize: theme.textSize
                        }
                        OmarchyComboBox {
                            id: decCombo
                            Layout.fillWidth: true
                            editable: true
                            model: backend.ruleActionOptions
                        }

                        Label {
                            text: "Quick Tap"
                            color: theme.muted
                            font.pixelSize: theme.textSize
                        }
                        OmarchyComboBox {
                            id: tapCombo
                            Layout.fillWidth: true
                            editable: true
                            model: backend.ruleActionOptions
                        }
                    }

                    Label {
                        text: "Pick a built-in action or type custom shortcut:MODS,Key, hypr:dispatcher args, or cmd:command."
                        font.pixelSize: theme.textSize - 2
                        color: theme.muted
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                    }
                }

                // Live Human-Readable Rule Preview
                Rectangle {
                    Layout.fillWidth: true
                    radius: Math.min(6, theme.radius)
                    color: theme.darkBackground
                    border.color: theme.light ? Qt.rgba(0, 0, 0, 0.12) : Qt.rgba(1, 1, 1, 0.10)
                    border.width: 1
                    implicitHeight: previewLbl.implicitHeight + 16

                    Label {
                        id: previewLbl
                        anchors.fill: parent
                        anchors.margins: 8
                        wrapMode: Text.Wrap
                        font.pixelSize: theme.textSize - 1
                        color: theme.foreground
                        text: "When " + (classField.text.trim() !== "" ? ("'" + classField.text.trim() + "'") : "matching app") +
                              " is active (" + dlg.selectedEdge.toUpperCase() + "): " +
                              (dlg.isVerticalEdge ? "Up " : "Right ") + backend.actionDisplayName(incCombo.editText) + " / " +
                              (dlg.isVerticalEdge ? "Down " : "Left ") + backend.actionDisplayName(decCombo.editText) +
                              (tapCombo.editText.trim() !== "" && tapCombo.editText.trim() !== "none"
                               ? (" · Tap: " + backend.actionDisplayName(tapCombo.editText))
                               : "")
                    }
                }
            }
        }

        // Dialog Buttons
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Item { Layout.fillWidth: true }

            OmarchyButton {
                text: "Cancel"
                onClicked: dlg.reject()
            }
            OmarchyButton {
                variant: "primary"
                enabled: classField.text.trim() !== ""
                text: dlg.isEditing ? "Save Changes" : "Add Override"
                onClicked: {
                    if (dlg.isEditing) {
                        backend.updateAppRule(dlg.editingIndex, classField.text, dlg.selectedEdge,
                                              incCombo.editText, decCombo.editText, tapCombo.editText)
                    } else {
                        backend.addAppRule(classField.text, dlg.selectedEdge,
                                           incCombo.editText, decCombo.editText, tapCombo.editText)
                    }
                    dlg.accept()
                }
            }
        }
    }
}
