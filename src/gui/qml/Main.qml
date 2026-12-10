import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    title: "ASUS Smart Gesture"
    width: 960
    height: 660
    minimumWidth: 740
    minimumHeight: 520
    visible: true
    color: theme.background

    Material.theme: theme.light ? Material.Light : Material.Dark
    Material.accent: theme.accent
    Material.background: theme.background
    Material.foreground: theme.foreground

    property int currentTab: 0

    Shortcut { sequence: "Ctrl+1"; onActivated: win.currentTab = 0 }
    Shortcut { sequence: "Ctrl+2"; onActivated: win.currentTab = 1 }
    Shortcut { sequence: "Ctrl+3"; onActivated: win.currentTab = 2 }
    Shortcut { sequence: "Ctrl+4"; onActivated: win.currentTab = 3 }
    Shortcut { sequence: "Ctrl+R"; onActivated: backend.refreshDiagnostics() }
    Shortcut { sequence: "Ctrl+Q"; onActivated: Qt.quit() }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // Sidebar Navigation
        Rectangle {
            Layout.fillHeight: true
            Layout.preferredWidth: 220
            color: theme.surface

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 14
                spacing: 8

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
                            font.pixelSize: 15
                            font.bold: true
                            color: theme.foreground
                        }
                        Label {
                            text: "v" + backend.appVersion
                            font.pixelSize: 11
                            color: theme.muted
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 1
                    color: theme.border
                    Layout.topMargin: 6
                    Layout.bottomMargin: 6
                }

                Repeater {
                    model: [
                        { label: "Gestures", idx: 0 },
                        { label: "Calibrate & Test", idx: 1 },
                        { label: "OSD & System", idx: 2 },
                        { label: "Diagnostics", idx: 3 }
                    ]

                    Button {
                        id: navBtn
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.preferredHeight: 38
                        flat: true
                        text: modelData.label
                        background: Rectangle {
                            radius: theme.radius
                            color: win.currentTab === navBtn.modelData.idx
                                   ? theme.accent
                                   : (navBtn.hovered ? theme.surfaceElevated : "transparent")
                        }
                        contentItem: Label {
                            text: navBtn.text
                            color: win.currentTab === navBtn.modelData.idx ? theme.accentForeground : theme.foreground
                            font.weight: win.currentTab === navBtn.modelData.idx ? Font.DemiBold : Font.Normal
                            verticalAlignment: Text.AlignVCenter
                            leftPadding: 10
                        }
                        onClicked: win.currentTab = modelData.idx
                    }
                }

                Item { Layout.fillHeight: true }

                // Live Service Status Footer Card
                Rectangle {
                    Layout.fillWidth: true
                    radius: theme.radius
                    color: theme.surfaceElevated
                    border.color: theme.border
                    border.width: 1
                    implicitHeight: footerCol.implicitHeight + 18

                    ColumnLayout {
                        id: footerCol
                        anchors.fill: parent
                        anchors.margins: 10
                        spacing: 6

                        RowLayout {
                            spacing: 6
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
                                font.pixelSize: 12
                                font.weight: Font.Medium
                                color: theme.foreground
                                Layout.fillWidth: true
                            }
                        }

                        Button {
                            id: svcToggleBtn
                            Layout.fillWidth: true
                            Layout.preferredHeight: 34
                            text: backend.daemonRunning
                                  ? (backend.daemonPaused ? "Resume" : "Pause")
                                  : "Start Service"
                            background: Rectangle {
                                radius: theme.radius
                                color: svcToggleBtn.hovered ? theme.border : theme.surface
                                border.color: theme.border
                                border.width: 1
                            }
                            contentItem: Label {
                                text: svcToggleBtn.text
                                color: theme.foreground
                                font.weight: Font.Medium
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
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

        // Subtle divider
        Rectangle {
            Layout.fillHeight: true
            Layout.preferredWidth: 1
            color: theme.border
        }

        // Main Content Pane
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            StackLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.margins: 18
                currentIndex: win.currentTab

                GesturesPage {
                    onOpenDiagnostics: win.currentTab = 3
                }
                CalibrationPage {}
                OsdAndAppPage {}
                DiagnosticsPage {}
            }

            // Bottom status strip
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 30
                color: theme.surface

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 16
                    anchors.rightMargin: 16

                    Label {
                        text: backend.statusBanner !== "" ? backend.statusBanner : "Changes save automatically and apply live."
                        font.pixelSize: 11
                        color: theme.muted
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }

                    Label {
                        text: "Ctrl+1..4 Switch Tab · Ctrl+Q Quit"
                        font.pixelSize: 11
                        color: theme.muted
                    }
                }
            }
        }
    }
}
