import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    title: "ASUS Smart Gesture"
    width: 980
    height: 680
    minimumWidth: 760
    minimumHeight: 540
    visible: true
    color: theme.background

    Material.theme: theme.light ? Material.Light : Material.Dark
    Material.accent: theme.accent
    Material.background: theme.background
    Material.foreground: theme.foreground

    property int currentTab: 0
    property string pendingResetEdge: ""
    readonly property bool dialogOpen: resetDialog.opened || addRuleDialog.opened || shortcutsDialog.opened

    Shortcut { sequence: "Ctrl+1"; enabled: !win.dialogOpen; onActivated: win.currentTab = 0 }
    Shortcut { sequence: "Ctrl+2"; enabled: !win.dialogOpen; onActivated: win.currentTab = 1 }
    Shortcut { sequence: "Ctrl+3"; enabled: !win.dialogOpen; onActivated: win.currentTab = 2 }
    Shortcut { sequence: "Ctrl+4"; enabled: !win.dialogOpen; onActivated: win.currentTab = 3 }
    Shortcut { sequence: "Ctrl+R"; enabled: !win.dialogOpen; onActivated: backend.refreshDiagnostics() }
    Shortcut { sequence: "Ctrl+Z"; enabled: !win.dialogOpen && backend.canUndoReset; onActivated: backend.undoLastReset() }
    Shortcut { sequence: "Space";  enabled: !win.dialogOpen && backend.daemonRunning; onActivated: backend.togglePause() }
    Shortcut { sequence: "?";      enabled: !win.dialogOpen; onActivated: shortcutsDialog.open() }
    Shortcut { sequence: "F1";     enabled: !win.dialogOpen; onActivated: shortcutsDialog.open() }
    Shortcut { sequence: "Ctrl+Q"; onActivated: Qt.quit() }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // Omarchy Navigation Rail
        Rectangle {
            Layout.fillHeight: true
            Layout.preferredWidth: 216
            color: theme.darkerBackground

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 14
                spacing: 6

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10
                    Image {
                        source: "qrc:/asus-smart-gesture.svg"
                        sourceSize.width: 28
                        sourceSize.height: 28
                        Layout.preferredWidth: 28
                        Layout.preferredHeight: 28
                    }
                    ColumnLayout {
                        spacing: 0
                        Label {
                            text: "Smart Gesture"
                            font.pixelSize: theme.textSize + 3
                            font.weight: Font.DemiBold
                            color: theme.foreground
                        }
                        Label {
                            text: "v" + backend.appVersion + " · Omarchy"
                            font.pixelSize: theme.textSize - 2
                            color: theme.muted
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 1
                    color: Qt.rgba(theme.border.r, theme.border.g, theme.border.b, 0.55)
                    Layout.topMargin: 8
                    Layout.bottomMargin: 6
                }

                Repeater {
                    model: [
                        { label: "Gestures",         key: "1", idx: 0 },
                        { label: "Calibrate & Test", key: "2", idx: 1 },
                        { label: "OSD & Rules",      key: "3", idx: 2 },
                        { label: "Diagnostics",      key: "4", idx: 3 }
                    ]

                    Button {
                        id: navBtn
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.preferredHeight: 36
                        hoverEnabled: true
                        flat: true
                        background: Rectangle {
                            radius: Math.min(8, theme.radius)
                            color: win.currentTab === navBtn.modelData.idx
                                   ? theme.accent
                                   : (navBtn.hovered
                                      ? Qt.rgba(theme.foreground.r, theme.foreground.g, theme.foreground.b, 0.08)
                                      : "transparent")
                            Behavior on color { ColorAnimation { duration: 100 } }
                        }
                        contentItem: RowLayout {
                            spacing: 6
                            Label {
                                text: navBtn.modelData.label
                                font.pixelSize: theme.textSize
                                font.weight: win.currentTab === navBtn.modelData.idx ? Font.DemiBold : Font.Normal
                                color: win.currentTab === navBtn.modelData.idx ? theme.accentForeground : theme.foreground
                                Layout.fillWidth: true
                                leftPadding: 8
                            }
                            Label {
                                text: "⌃" + navBtn.modelData.key
                                font.pixelSize: theme.textSize - 2
                                font.family: "monospace"
                                color: win.currentTab === navBtn.modelData.idx ? theme.accentForeground : theme.muted
                                opacity: 0.75
                                rightPadding: 6
                            }
                        }
                        onClicked: win.currentTab = modelData.idx
                    }
                }

                Item { Layout.fillHeight: true }

                OmarchyButton {
                    Layout.fillWidth: true
                    variant: "ghost"
                    text: "Shortcuts (?)"
                    onClicked: shortcutsDialog.open()
                }

                // Live Service Status Card
                Rectangle {
                    Layout.fillWidth: true
                    radius: theme.radius
                    color: theme.surface
                    border.color: Qt.rgba(theme.border.r, theme.border.g, theme.border.b, 0.65)
                    border.width: 1
                    implicitHeight: footerCol.implicitHeight + 18

                    ColumnLayout {
                        id: footerCol
                        anchors.fill: parent
                        anchors.margins: 10
                        spacing: 8

                        RowLayout {
                            spacing: 8
                            Rectangle {
                                Layout.preferredWidth: 8
                                Layout.preferredHeight: 8
                                radius: 4
                                color: backend.daemonRunning
                                       ? (backend.daemonPaused ? theme.warning : theme.success)
                                       : theme.danger
                            }
                            Label {
                                text: backend.daemonRunning
                                      ? (backend.daemonPaused ? "Gestures Paused" : "Service Active")
                                      : "Service Stopped"
                                font.pixelSize: theme.textSize
                                font.weight: Font.Medium
                                color: theme.foreground
                                Layout.fillWidth: true
                            }
                        }

                        OmarchyButton {
                            Layout.fillWidth: true
                            variant: backend.daemonRunning ? "secondary" : "primary"
                            text: backend.daemonRunning
                                  ? (backend.daemonPaused ? "Resume" : "Pause")
                                  : "Start Service"
                            onClicked: {
                                if (backend.daemonRunning) {
                                    backend.togglePause()
                                } else {
                                    backend.enableAndStartService()
                                }
                            }
                        }
                    }
                }
            }
        }

        // Hairline Divider
        Rectangle {
            Layout.fillHeight: true
            Layout.preferredWidth: 1
            color: Qt.rgba(theme.border.r, theme.border.g, theme.border.b, 0.6)
        }

        // Main Content Pane (StackLayout pages padded via inner margins per Omarchy pattern)
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            StackLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: win.currentTab

                Item {
                    GesturesPage {
                        anchors.fill: parent
                        anchors.margins: 18
                        onOpenDiagnostics: win.currentTab = 3
                        onRequestResetEdge: function(edge) {
                            win.pendingResetEdge = edge
                            resetDialog.open()
                        }
                    }
                }
                Item {
                    CalibrationPage {
                        anchors.fill: parent
                        anchors.margins: 18
                    }
                }
                Item {
                    OsdAndAppPage {
                        anchors.fill: parent
                        anchors.margins: 18
                        onRequestFactoryReset: {
                            win.pendingResetEdge = ""
                            resetDialog.open()
                        }
                        onRequestAddAppRule: addRuleDialog.open()
                    }
                }
                Item {
                    DiagnosticsPage {
                        anchors.fill: parent
                        anchors.margins: 18
                    }
                }
            }

            // Bottom Status & Undo Strip
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 34
                color: theme.darkerBackground

                Rectangle {
                    anchors.top: parent.top
                    anchors.left: parent.left
                    anchors.right: parent.right
                    height: 1
                    color: Qt.rgba(theme.border.r, theme.border.g, theme.border.b, 0.5)
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 16
                    anchors.rightMargin: 16
                    spacing: 10

                    Label {
                        text: backend.statusBanner !== ""
                              ? backend.statusBanner
                              : "All changes save atomically and hot-reload live."
                        font.pixelSize: theme.textSize - 1
                        color: theme.muted
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }

                    OmarchyButton {
                        visible: backend.canUndoReset
                        variant: "ghost"
                        text: "Undo (Ctrl+Z)"
                        implicitHeight: 24
                        leftPadding: 8
                        rightPadding: 8
                        onClicked: backend.undoLastReset()
                    }

                    Label {
                        text: "Space Pause · ? Shortcuts · Ctrl+Q Quit"
                        font.pixelSize: theme.textSize - 2
                        font.family: "monospace"
                        color: theme.muted
                    }
                }
            }
        }
    }

    // Confirmation Dialog for Per-Edge or Full Factory Reset
    Dialog {
        id: resetDialog
        anchors.centerIn: Overlay.overlay
        modal: true
        title: win.pendingResetEdge !== ""
               ? ("Reset " + win.pendingResetEdge.toUpperCase() + " Edge?")
               : "Restore Factory Defaults?"
        Material.roundedScale: theme.radius
        background: Rectangle {
            color: theme.surface
            border.color: theme.border
            border.width: 1
            radius: theme.radius
        }

        ColumnLayout {
            implicitWidth: 360
            spacing: 14

            Label {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                color: theme.muted
                font.pixelSize: theme.textSize
                text: win.pendingResetEdge !== ""
                      ? ("This resets the " + win.pendingResetEdge + " edge zone width, sensitivity, and actions back to their defaults. You can undo right after.")
                      : "This restores all gesture zones, steps, OSD settings, and rules to factory defaults. You can undo immediately with Ctrl+Z."
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Item { Layout.fillWidth: true }
                OmarchyButton {
                    text: "Cancel"
                    onClicked: resetDialog.reject()
                }
                OmarchyButton {
                    variant: "danger"
                    text: win.pendingResetEdge !== "" ? "Reset Edge" : "Reset Everything"
                    onClicked: {
                        if (win.pendingResetEdge !== "") {
                            backend.resetEdge(win.pendingResetEdge)
                        } else {
                            backend.resetDefaults()
                        }
                        resetDialog.accept()
                    }
                }
            }
        }
    }

    // Add App-Specific Override Dialog
    Dialog {
        id: addRuleDialog
        anchors.centerIn: Overlay.overlay
        modal: true
        title: "Add Application Rule"
        Material.roundedScale: theme.radius
        background: Rectangle {
            color: theme.surface
            border.color: theme.border
            border.width: 1
            radius: theme.radius
        }
        onOpened: {
            classField.text = ""
            classField.forceActiveFocus()
        }

        ColumnLayout {
            implicitWidth: 380
            spacing: 10

            TextField {
                id: classField
                Layout.fillWidth: true
                placeholderText: "Hyprland window class (e.g. firefox, spotify)"
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Label { text: "Edge"; color: theme.muted; Layout.preferredWidth: 70 }
                ComboBox {
                    id: ruleEdgeBox
                    Layout.fillWidth: true
                    model: ["top", "left", "right", "bottom"]
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Label { text: "Up / Right"; color: theme.muted; Layout.preferredWidth: 70 }
                ComboBox {
                    id: ruleIncBox
                    Layout.fillWidth: true
                    model: backend.availableActions
                    currentIndex: Math.max(0, backend.availableActions.indexOf("workspace_next"))
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Label { text: "Down / Left"; color: theme.muted; Layout.preferredWidth: 70 }
                ComboBox {
                    id: ruleDecBox
                    Layout.fillWidth: true
                    model: backend.availableActions
                    currentIndex: Math.max(0, backend.availableActions.indexOf("workspace_prev"))
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Item { Layout.fillWidth: true }
                OmarchyButton {
                    text: "Cancel"
                    onClicked: addRuleDialog.reject()
                }
                OmarchyButton {
                    variant: "primary"
                    enabled: classField.text.trim() !== ""
                    text: "Add Rule"
                    onClicked: {
                        backend.addAppRule(classField.text, ruleEdgeBox.currentText,
                                           ruleIncBox.currentText, ruleDecBox.currentText, "none")
                        addRuleDialog.accept()
                    }
                }
            }
        }
    }

    // Omarchy Keyboard Shortcuts Overlay
    Dialog {
        id: shortcutsDialog
        anchors.centerIn: Overlay.overlay
        modal: true
        title: "Keyboard Shortcuts"
        Material.roundedScale: theme.radius
        background: Rectangle {
            color: theme.surface
            border.color: theme.border
            border.width: 1
            radius: theme.radius
        }

        ColumnLayout {
            implicitWidth: 340
            spacing: 8

            Repeater {
                model: [
                    { key: "Ctrl + 1..4", desc: "Switch sections" },
                    { key: "Space",       desc: "Pause / resume gesture service" },
                    { key: "Ctrl + Z",    desc: "Undo last preset or reset" },
                    { key: "Ctrl + R",    desc: "Re-run hardware diagnostics" },
                    { key: "? / F1",      desc: "Show keyboard shortcuts" },
                    { key: "Ctrl + Q",    desc: "Quit window" }
                ]
                RowLayout {
                    required property var modelData
                    Layout.fillWidth: true
                    Label {
                        text: modelData.key
                        font.family: "monospace"
                        font.bold: true
                        color: theme.accent
                        Layout.preferredWidth: 110
                    }
                    Label {
                        text: modelData.desc
                        color: theme.foreground
                        Layout.fillWidth: true
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 6
                Item { Layout.fillWidth: true }
                OmarchyButton {
                    variant: "primary"
                    text: "Close"
                    onClicked: shortcutsDialog.close()
                }
            }
        }
    }
}
