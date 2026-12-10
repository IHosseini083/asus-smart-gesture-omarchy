import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    title: "ASUS Smart Gesture"
    width: 980
    height: 680
    minimumWidth: 420
    minimumHeight: 460
    visible: true
    color: theme.background

    Material.theme: theme.light ? Material.Light : Material.Dark
    Material.accent: theme.accent
    Material.background: theme.background
    Material.foreground: theme.foreground

    property int currentTab: 0
    property string pendingResetEdge: ""
    property bool sidebarCollapsed: false

    readonly property bool compactShell: win.width < 780
    readonly property bool ultraCompact: win.width < 520
    readonly property int pageMargin: win.width < 560 ? 12 : 18
    readonly property bool dialogOpen: resetDialog.opened || appRuleDialog.opened || shortcutsDialog.opened || aboutDialog.opened
    readonly property color hairline: theme.light ? Qt.rgba(0, 0, 0, 0.11) : Qt.rgba(1, 1, 1, 0.09)
    readonly property color serviceColor: backend.daemonRunning
                                          ? (backend.daemonPaused ? theme.warning : theme.success)
                                          : theme.danger
    readonly property bool hasUpdate: backend.updateState === "available"

    readonly property var navItems: [
        { label: "Gestures",         shortLabel: "Gestures",    icon: "gestures",    key: "1", idx: 0 },
        { label: "Calibrate & Test", shortLabel: "Calibrate",   icon: "calibrate",   key: "2", idx: 1 },
        { label: "OSD & Rules",      shortLabel: "OSD & Rules", icon: "osd",         key: "3", idx: 2 },
        { label: "Diagnostics",      shortLabel: "Diagnostics", icon: "diagnostics", key: "4", idx: 3 }
    ]

    Shortcut { sequence: "Ctrl+1"; enabled: !win.dialogOpen; onActivated: win.currentTab = 0 }
    Shortcut { sequence: "Ctrl+2"; enabled: !win.dialogOpen; onActivated: win.currentTab = 1 }
    Shortcut { sequence: "Ctrl+3"; enabled: !win.dialogOpen; onActivated: win.currentTab = 2 }
    Shortcut { sequence: "Ctrl+4"; enabled: !win.dialogOpen; onActivated: win.currentTab = 3 }
    Shortcut { sequence: "Ctrl+B"; enabled: !win.dialogOpen && !win.compactShell; onActivated: win.sidebarCollapsed = !win.sidebarCollapsed }
    Shortcut { sequence: "Ctrl+U"; enabled: !win.dialogOpen; onActivated: { aboutDialog.open(); backend.checkForUpdates() } }
    Shortcut { sequence: "Ctrl+R"; enabled: !win.dialogOpen; onActivated: backend.refreshDiagnostics() }
    Shortcut { sequence: "Ctrl+Z"; enabled: !win.dialogOpen && backend.canUndoReset; onActivated: backend.undoLastReset() }
    Shortcut { sequence: "Space";  enabled: !win.dialogOpen && backend.daemonRunning; onActivated: backend.togglePause() }
    Shortcut { sequence: "?";      enabled: !win.dialogOpen; onActivated: shortcutsDialog.open() }
    Shortcut { sequence: "F1";     enabled: !win.dialogOpen; onActivated: shortcutsDialog.open() }
    Shortcut { sequence: "Ctrl+Q"; onActivated: Qt.quit() }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Compact Top Shell (automatically active in narrow / half-screen tiling widths)
        Rectangle {
            visible: win.compactShell
            Layout.fillWidth: true
            implicitHeight: topShellCol.implicitHeight
            color: theme.darkerBackground

            ColumnLayout {
                id: topShellCol
                anchors.fill: parent
                spacing: 0

                // Row 1: Brand + Live Service Pill + Shortcuts Icon
                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: 12
                    Layout.rightMargin: 12
                    Layout.topMargin: 9
                    Layout.bottomMargin: 8
                    spacing: 8

                    Image {
                        source: "qrc:/asus-smart-gesture.svg"
                        sourceSize.width: 22
                        sourceSize.height: 22
                        Layout.preferredWidth: 22
                        Layout.preferredHeight: 22
                    }

                    Label {
                        text: "Smart Gesture"
                        font.pixelSize: theme.textSize + 2
                        font.weight: Font.DemiBold
                        color: theme.foreground
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }

                    // Inline Service Status + Quick Pause/Resume/Start Button
                    OmarchyButton {
                        compact: true
                        variant: backend.daemonRunning ? "secondary" : "primary"
                        indicatorColor: backend.daemonRunning ? win.serviceColor : "transparent"
                        iconName: backend.daemonRunning ? (backend.daemonPaused ? "play" : "pause") : "play"
                        text: {
                            if (!backend.daemonRunning) return win.ultraCompact ? "Start" : "Start Service"
                            if (backend.daemonPaused) return win.ultraCompact ? "Resume" : "Paused · Resume"
                            return win.ultraCompact ? "Pause" : "Active · Pause"
                        }
                        tooltipText: backend.daemonRunning
                                     ? (backend.daemonPaused ? "Resume gesture daemon (Space)" : "Pause gesture daemon (Space)")
                                     : "Start background gesture service"
                        onClicked: {
                            if (backend.daemonRunning) backend.togglePause()
                            else backend.enableAndStartService()
                        }
                    }

                    OmarchyButton {
                        visible: !win.ultraCompact
                        compact: true
                        variant: "ghost"
                        iconOnly: true
                        iconName: "github"
                        tooltipText: "GitHub: " + backend.repoUrl
                        onClicked: backend.openGitHubRepo()
                    }

                    OmarchyButton {
                        compact: true
                        variant: "ghost"
                        iconOnly: true
                        iconName: "download"
                        indicatorColor: win.hasUpdate ? theme.accent : "transparent"
                        tooltipText: win.hasUpdate ? ("Update available: v" + backend.latestVersion) : "About & check for updates (Ctrl+U)"
                        onClicked: aboutDialog.open()
                    }

                    OmarchyButton {
                        compact: true
                        variant: "ghost"
                        iconOnly: true
                        iconName: "keyboard"
                        tooltipText: "Keyboard shortcuts (?)"
                        onClicked: shortcutsDialog.open()
                    }
                }

                // Row 2: Full-width Adaptive Navigation Strip
                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: 10
                    Layout.rightMargin: 10
                    Layout.bottomMargin: 8
                    spacing: 4

                    Repeater {
                        model: win.navItems

                        Button {
                            id: topNavBtn
                            required property var modelData
                            readonly property bool selected: win.currentTab === modelData.idx
                            Layout.fillWidth: true
                            Layout.preferredHeight: 34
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

                            HoverHandler {
                                cursorShape: Qt.PointingHandCursor
                            }

                            ToolTip.visible: win.ultraCompact && topNavBtn.hovered
                            ToolTip.delay: 400
                            ToolTip.text: topNavBtn.modelData.label + " (Ctrl+" + topNavBtn.modelData.key + ")"

                            background: Rectangle {
                                radius: Math.min(8, theme.radius)
                                color: topNavBtn.selected
                                       ? Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, theme.light ? 0.14 : 0.17)
                                       : (topNavBtn.hovered
                                          ? (theme.light ? Qt.rgba(0, 0, 0, 0.06) : Qt.rgba(1, 1, 1, 0.07))
                                          : "transparent")
                                border.width: topNavBtn.visualFocus ? 1.5 : (topNavBtn.selected ? 1 : 0)
                                border.color: topNavBtn.visualFocus
                                              ? theme.accent
                                              : Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.45)
                                Behavior on color { ColorAnimation { duration: 100 } }
                            }

                            contentItem: RowLayout {
                                spacing: 6
                                Item { Layout.fillWidth: true }
                                OmarchyIcon {
                                    name: topNavBtn.modelData.icon
                                    color: topNavBtn.selected ? theme.accent : theme.muted
                                    Layout.preferredWidth: 15
                                    Layout.preferredHeight: 15
                                }
                                Label {
                                    visible: win.width >= 450
                                    text: topNavBtn.modelData.shortLabel
                                    font.pixelSize: theme.textSize - 1
                                    font.weight: topNavBtn.selected ? Font.DemiBold : Font.Medium
                                    color: topNavBtn.selected ? theme.foreground : theme.muted
                                    elide: Text.ElideRight
                                }
                                Item { Layout.fillWidth: true }
                            }

                            onClicked: win.currentTab = modelData.idx
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 1
                    color: win.hairline
                }
            }
        }

        // Main Workspace Row (Sidebar when wide + Content Stack)
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // Refined Left Sidebar (wide widths, collapsible to 58px icon rail)
            Rectangle {
                visible: !win.compactShell
                Layout.fillHeight: true
                Layout.preferredWidth: win.sidebarCollapsed ? 58 : 216
                color: theme.darkerBackground

                Behavior on Layout.preferredWidth {
                    NumberAnimation { duration: 140; easing.type: Easing.OutCubic }
                }

                ColumnLayout {
                    anchors.fill: parent
                    anchors.leftMargin: win.sidebarCollapsed ? 7 : 12
                    anchors.rightMargin: win.sidebarCollapsed ? 7 : 12
                    anchors.topMargin: 12
                    anchors.bottomMargin: 12
                    spacing: 6

                    // Sidebar Header: Brand + Collapse Toggle
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: win.sidebarCollapsed ? 0 : 8

                        Image {
                            visible: !win.sidebarCollapsed
                            source: "qrc:/asus-smart-gesture.svg"
                            sourceSize.width: 24
                            sourceSize.height: 24
                            Layout.preferredWidth: 24
                            Layout.preferredHeight: 24
                            Layout.leftMargin: 4
                        }

                        Label {
                            visible: !win.sidebarCollapsed
                            text: "Smart Gesture"
                            font.pixelSize: theme.textSize + 2
                            font.weight: Font.DemiBold
                            color: theme.foreground
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }

                        OmarchyButton {
                            compact: true
                            variant: "ghost"
                            iconOnly: true
                            iconName: "sidebar"
                            Layout.fillWidth: win.sidebarCollapsed
                            Layout.preferredHeight: 34
                            tooltipText: win.sidebarCollapsed ? "Expand sidebar (Ctrl+B)" : "Collapse sidebar (Ctrl+B)"
                            onClicked: win.sidebarCollapsed = !win.sidebarCollapsed
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 1
                        color: win.hairline
                        Layout.topMargin: 4
                        Layout.bottomMargin: 4
                    }

                    // Navigation Items
                    Repeater {
                        model: win.navItems

                        Button {
                            id: navBtn
                            required property var modelData
                            readonly property bool selected: win.currentTab === modelData.idx

                            Layout.fillWidth: true
                            Layout.preferredHeight: 38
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

                            HoverHandler {
                                cursorShape: Qt.PointingHandCursor
                            }

                            ToolTip.visible: win.sidebarCollapsed && navBtn.hovered
                            ToolTip.delay: 350
                            ToolTip.text: navBtn.modelData.label + " (Ctrl+" + navBtn.modelData.key + ")"

                            background: Rectangle {
                                radius: Math.min(8, theme.radius)
                                color: navBtn.selected
                                       ? Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, theme.light ? 0.14 : 0.16)
                                       : (navBtn.hovered
                                          ? (theme.light ? Qt.rgba(0, 0, 0, 0.055) : Qt.rgba(1, 1, 1, 0.07))
                                          : "transparent")
                                border.width: navBtn.visualFocus ? 1.5 : 0
                                border.color: theme.accent
                                Behavior on color { ColorAnimation { duration: 100 } }

                                // Semantic left indicator bar marking the active section
                                Rectangle {
                                    visible: navBtn.selected
                                    width: 3
                                    height: 18
                                    radius: 1.5
                                    anchors.left: parent.left
                                    anchors.leftMargin: 3
                                    anchors.verticalCenter: parent.verticalCenter
                                    color: theme.accent
                                }
                            }

                            contentItem: RowLayout {
                                spacing: win.sidebarCollapsed ? 0 : 10

                                Item {
                                    visible: !win.sidebarCollapsed
                                    Layout.preferredWidth: 8
                                }
                                Item {
                                    visible: win.sidebarCollapsed
                                    Layout.fillWidth: true
                                }

                                OmarchyIcon {
                                    name: navBtn.modelData.icon
                                    color: navBtn.selected ? theme.accent : theme.muted
                                    Layout.preferredWidth: 16
                                    Layout.preferredHeight: 16
                                    Layout.alignment: Qt.AlignVCenter
                                }

                                Label {
                                    visible: !win.sidebarCollapsed
                                    text: navBtn.modelData.label
                                    font.pixelSize: theme.textSize
                                    font.weight: navBtn.selected ? Font.DemiBold : Font.Medium
                                    color: navBtn.selected ? theme.foreground : theme.muted
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                    Layout.alignment: Qt.AlignVCenter
                                }

                                Label {
                                    visible: !win.sidebarCollapsed
                                    text: "⌃" + navBtn.modelData.key
                                    font.pixelSize: theme.textSize - 2
                                    font.family: "monospace"
                                    color: navBtn.selected ? theme.accent : theme.muted
                                    opacity: navBtn.selected ? 0.9 : 0.65
                                    rightPadding: 8
                                    Layout.alignment: Qt.AlignVCenter
                                }

                                Item {
                                    visible: win.sidebarCollapsed
                                    Layout.fillWidth: true
                                }
                            }

                            onClicked: win.currentTab = modelData.idx
                        }
                    }

                    Item { Layout.fillHeight: true }

                    // Expanded Service Status Card
                    Rectangle {
                        visible: !win.sidebarCollapsed
                        Layout.fillWidth: true
                        radius: theme.radius
                        color: theme.surface
                        border.color: win.hairline
                        border.width: 1
                        implicitHeight: footerCol.implicitHeight + 20

                        ColumnLayout {
                            id: footerCol
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 9

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8

                                Rectangle {
                                    Layout.preferredWidth: 8
                                    Layout.preferredHeight: 8
                                    radius: 4
                                    color: win.serviceColor
                                }

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 1
                                    Label {
                                        text: backend.daemonRunning
                                              ? (backend.daemonPaused ? "Gestures Paused" : "Service Active")
                                              : "Service Stopped"
                                        font.pixelSize: theme.textSize
                                        font.weight: Font.DemiBold
                                        color: theme.foreground
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }
                                    Label {
                                        text: backend.daemonRunning
                                              ? (backend.daemonPaused ? "Press Space to resume" : "Listening passively")
                                              : "Background daemon off"
                                        font.pixelSize: theme.textSize - 2
                                        color: theme.muted
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }
                                }
                            }

                            OmarchyButton {
                                Layout.fillWidth: true
                                compact: true
                                variant: backend.daemonRunning ? "secondary" : "primary"
                                iconName: backend.daemonRunning ? (backend.daemonPaused ? "play" : "pause") : "play"
                                text: backend.daemonRunning
                                      ? (backend.daemonPaused ? "Resume" : "Pause")
                                      : "Start Service"
                                onClicked: {
                                    if (backend.daemonRunning) backend.togglePause()
                                    else backend.enableAndStartService()
                                }
                            }
                        }
                    }

                    // Collapsed Service Quick Button (centered icon with top-right status badge)
                    OmarchyButton {
                        visible: win.sidebarCollapsed
                        Layout.fillWidth: true
                        Layout.preferredHeight: 36
                        compact: true
                        variant: backend.daemonRunning ? "secondary" : "primary"
                        iconOnly: true
                        iconName: backend.daemonRunning ? (backend.daemonPaused ? "play" : "pause") : "play"
                        indicatorColor: backend.daemonRunning ? win.serviceColor : "transparent"
                        tooltipText: backend.daemonRunning
                                     ? (backend.daemonPaused ? "Service Paused (click to resume)" : "Service Active (click to pause)")
                                     : "Service Stopped (click to start)"
                        onClicked: {
                            if (backend.daemonRunning) backend.togglePause()
                            else backend.enableAndStartService()
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 1
                        color: win.hairline
                        Layout.topMargin: 2
                        Layout.bottomMargin: 2
                    }

                    // Expanded Footer Links: GitHub + Updates + Shortcuts
                    ColumnLayout {
                        visible: !win.sidebarCollapsed
                        Layout.fillWidth: true
                        spacing: 4

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 4

                            OmarchyButton {
                                Layout.fillWidth: true
                                compact: true
                                variant: "ghost"
                                iconName: "github"
                                text: "GitHub"
                                tooltipText: backend.repoUrl
                                onClicked: backend.openGitHubRepo()
                            }

                            OmarchyButton {
                                Layout.fillWidth: true
                                compact: true
                                variant: "ghost"
                                iconName: "download"
                                indicatorColor: win.hasUpdate ? theme.accent : "transparent"
                                text: win.hasUpdate ? "Update" : "Updates"
                                tooltipText: "Check GitHub Releases for updates (Ctrl+U)"
                                onClicked: aboutDialog.open()
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 4

                            OmarchyButton {
                                compact: true
                                variant: "ghost"
                                iconName: "keyboard"
                                text: "Shortcuts"
                                tooltipText: "Keyboard shortcuts (?)"
                                onClicked: shortcutsDialog.open()
                            }

                            Item { Layout.fillWidth: true }

                            Label {
                                text: "v" + backend.appVersion
                                font.family: "monospace"
                                font.pixelSize: theme.textSize - 2
                                color: theme.muted
                                rightPadding: 6
                            }
                        }
                    }

                    // Collapsed Footer Icon Rail (all strictly centered)
                    ColumnLayout {
                        visible: win.sidebarCollapsed
                        Layout.fillWidth: true
                        spacing: 4

                        OmarchyButton {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 34
                            compact: true
                            variant: "ghost"
                            iconOnly: true
                            iconName: "github"
                            tooltipText: "GitHub: " + backend.repoUrl
                            onClicked: backend.openGitHubRepo()
                        }

                        OmarchyButton {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 34
                            compact: true
                            variant: "ghost"
                            iconOnly: true
                            iconName: "download"
                            indicatorColor: win.hasUpdate ? theme.accent : "transparent"
                            tooltipText: win.hasUpdate
                                         ? ("Update available: v" + backend.latestVersion)
                                         : ("About & updates (v" + backend.appVersion + ")")
                            onClicked: aboutDialog.open()
                        }

                        OmarchyButton {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 34
                            compact: true
                            variant: "ghost"
                            iconOnly: true
                            iconName: "keyboard"
                            tooltipText: "Keyboard shortcuts (?)"
                            onClicked: shortcutsDialog.open()
                        }
                    }
                }
            }

            // Sidebar Hairline Divider
            Rectangle {
                visible: !win.compactShell
                Layout.fillHeight: true
                Layout.preferredWidth: 1
                color: win.hairline
            }

            // Main Content Pane + Status Bar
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
                            anchors.margins: win.pageMargin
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
                            anchors.margins: win.pageMargin
                        }
                    }
                    Item {
                        OsdAndAppPage {
                            anchors.fill: parent
                            anchors.margins: win.pageMargin
                            onRequestFactoryReset: {
                                win.pendingResetEdge = ""
                                resetDialog.open()
                            }
                            onRequestAddAppRule: appRuleDialog.openForCreate()
                            onRequestEditAppRule: function(idx, rule) {
                                appRuleDialog.openForEdit(idx, rule)
                            }
                        }
                    }
                    Item {
                        DiagnosticsPage {
                            anchors.fill: parent
                            anchors.margins: win.pageMargin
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
                        color: win.hairline
                    }

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: win.pageMargin
                        anchors.rightMargin: win.pageMargin
                        spacing: 10

                        Label {
                            text: backend.statusBanner !== ""
                                  ? backend.statusBanner
                                  : "Changes save atomically and hot-reload live."
                            font.pixelSize: theme.textSize - 1
                            color: theme.muted
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }

                        OmarchyButton {
                            visible: backend.canUndoReset
                            compact: true
                            variant: "subtle"
                            iconName: "undo"
                            text: win.ultraCompact ? "Undo" : "Undo (Ctrl+Z)"
                            implicitHeight: 24
                            onClicked: backend.undoLastReset()
                        }

                        Label {
                            visible: !win.compactShell
                            text: "Space Pause · ? Shortcuts · Ctrl+Q Quit"
                            font.pixelSize: theme.textSize - 2
                            font.family: "monospace"
                            color: theme.muted
                        }
                    }
                }
            }
        }
    }

    // Confirmation Dialog for Per-Edge or Full Factory Reset
    Dialog {
        id: resetDialog
        anchors.centerIn: Overlay.overlay
        width: Math.max(280, Math.min(420, win.width - 36))
        modal: true
        focus: true
        padding: 18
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
            width: parent.width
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
                    iconName: "reset"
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

    // Add / Edit App-Specific Override Dialog
    AppRuleDialog {
        id: appRuleDialog
        width: Math.max(300, Math.min(500, win.width - 36))
        maxDialogHeight: Math.max(300, win.height - 96)
    }

    // Omarchy Keyboard Shortcuts Overlay
    Dialog {
        id: shortcutsDialog
        anchors.centerIn: Overlay.overlay
        width: Math.max(280, Math.min(400, win.width - 36))
        modal: true
        focus: true
        padding: 18
        title: "Keyboard Shortcuts"
        Material.roundedScale: theme.radius
        background: Rectangle {
            color: theme.surface
            border.color: theme.border
            border.width: 1
            radius: theme.radius
        }

        ColumnLayout {
            width: parent.width
            spacing: 10

            Repeater {
                model: [
                    { key: "Ctrl + 1..4", desc: "Switch sections" },
                    { key: "Ctrl + B",    desc: "Toggle compact sidebar" },
                    { key: "Ctrl + U",    desc: "Check for updates" },
                    { key: "Space",       desc: "Pause or resume gesture service" },
                    { key: "Ctrl + Z",    desc: "Undo last preset or reset" },
                    { key: "Ctrl + R",    desc: "Re-run hardware diagnostics" },
                    { key: "? / F1",      desc: "Show keyboard shortcuts" },
                    { key: "Ctrl + Q",    desc: "Quit window" }
                ]
                RowLayout {
                    required property var modelData
                    Layout.fillWidth: true
                    spacing: 10

                    Rectangle {
                        radius: Math.min(5, Math.max(3, theme.radius - 2))
                        color: theme.darkBackground
                        border.color: win.hairline
                        border.width: 1
                        Layout.preferredWidth: 104
                        implicitHeight: 24

                        Label {
                            anchors.centerIn: parent
                            text: modelData.key
                            font.family: "monospace"
                            font.pixelSize: theme.textSize - 1
                            font.weight: Font.DemiBold
                            color: theme.accent
                        }
                    }

                    Label {
                        text: modelData.desc
                        font.pixelSize: theme.textSize
                        color: theme.foreground
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 4
                Item { Layout.fillWidth: true }
                OmarchyButton {
                    variant: "primary"
                    text: "Close"
                    onClicked: shortcutsDialog.close()
                }
            }
        }
    }

    // About & Updates Dialog
    Dialog {
        id: aboutDialog
        anchors.centerIn: Overlay.overlay
        width: Math.max(290, Math.min(440, win.width - 36))
        modal: true
        focus: true
        padding: 18
        title: "About & Updates"
        Material.roundedScale: theme.radius
        background: Rectangle {
            color: theme.surface
            border.color: theme.border
            border.width: 1
            radius: theme.radius
        }

        ColumnLayout {
            width: parent.width
            spacing: 12

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Image {
                    source: "qrc:/asus-smart-gesture.svg"
                    sourceSize.width: 36
                    sourceSize.height: 36
                    Layout.preferredWidth: 36
                    Layout.preferredHeight: 36
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2

                    Label {
                        text: "ASUS Smart Gesture"
                        font.pixelSize: theme.textSize + 3
                        font.weight: Font.DemiBold
                        color: theme.foreground
                    }
                    Label {
                        text: "Installed version v" + backend.appVersion + " · Omarchy & Hyprland"
                        font.pixelSize: theme.textSize - 1
                        color: theme.muted
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                    }
                }
            }

            // GitHub Repository Box
            Rectangle {
                Layout.fillWidth: true
                radius: Math.min(8, theme.radius)
                color: theme.darkBackground
                border.color: win.hairline
                border.width: 1
                implicitHeight: repoCol.implicitHeight + 18

                ColumnLayout {
                    id: repoCol
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 6

                    Label {
                        text: "GitHub Repository"
                        font.pixelSize: theme.textSize - 2
                        font.weight: Font.DemiBold
                        color: theme.muted
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Label {
                            text: backend.repoUrl
                            font.family: "monospace"
                            font.pixelSize: theme.textSize - 1
                            color: theme.accent
                            elide: Text.ElideMiddle
                            Layout.fillWidth: true
                        }

                        OmarchyButton {
                            compact: true
                            variant: "secondary"
                            iconName: "external"
                            text: "Open"
                            onClicked: backend.openGitHubRepo()
                        }
                    }
                }
            }

            // Update Check Status Panel
            Rectangle {
                Layout.fillWidth: true
                radius: Math.min(8, theme.radius)
                color: backend.updateState === "available"
                       ? Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, theme.light ? 0.12 : 0.15)
                       : theme.darkBackground
                border.color: backend.updateState === "available"
                              ? Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.55)
                              : (backend.updateState === "error"
                                 ? Qt.rgba(theme.danger.r, theme.danger.g, theme.danger.b, 0.50)
                                 : win.hairline)
                border.width: 1
                implicitHeight: updCol.implicitHeight + 18

                ColumnLayout {
                    id: updCol
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 6

                    Label {
                        text: backend.updateMessage
                        font.pixelSize: theme.textSize
                        font.weight: backend.updateState === "available" ? Font.DemiBold : Font.Normal
                        color: backend.updateState === "error" ? theme.danger : theme.foreground
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                    }

                    Label {
                        visible: backend.updateState === "available"
                        text: "Update from your clone with ./scripts/update.sh or review the release notes on GitHub."
                        font.pixelSize: theme.textSize - 2
                        color: theme.muted
                        wrapMode: Text.Wrap
                        Layout.fillWidth: true
                    }
                }
            }

            // Dialog Actions
            Flow {
                Layout.fillWidth: true
                spacing: 8

                OmarchyButton {
                    variant: backend.updateState === "available" ? "secondary" : "primary"
                    iconName: "refresh"
                    enabled: backend.updateState !== "checking"
                    text: backend.updateState === "checking" ? "Checking..." : "Check for Updates"
                    onClicked: backend.checkForUpdates()
                }

                OmarchyButton {
                    visible: backend.updateState === "available"
                    variant: "primary"
                    iconName: "external"
                    text: "Open Release"
                    onClicked: backend.openLatestRelease()
                }

                OmarchyButton {
                    variant: "ghost"
                    text: "Close"
                    onClicked: aboutDialog.close()
                }
            }
        }
    }
}
