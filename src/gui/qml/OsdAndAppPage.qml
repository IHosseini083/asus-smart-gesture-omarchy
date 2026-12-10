import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ScrollView {
    id: root

    contentWidth: availableWidth
    clip: true

    ColumnLayout {
        width: root.availableWidth
        spacing: 14

        // OSD Settings Card
        Rectangle {
            Layout.fillWidth: true
            radius: theme.radius
            color: theme.surface
            border.color: theme.border
            border.width: 1
            implicitHeight: osdCol.implicitHeight + 24

            ColumnLayout {
                id: osdCol
                anchors.fill: parent
                anchors.margins: 14
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: "On-Screen Display (OSD)"
                        font.pixelSize: 15
                        font.bold: true
                        color: theme.foreground
                        Layout.fillWidth: true
                    }
                    Switch {
                        checked: backend.osdEnabled
                        onToggled: backend.osdEnabled = checked
                    }
                }

                GridLayout {
                    Layout.fillWidth: true
                    columns: 2
                    columnSpacing: 16
                    rowSpacing: 8
                    enabled: backend.osdEnabled

                    Label { text: "OSD backend"; color: theme.muted; font.pixelSize: 12 }
                    ComboBox {
                        id: backendCombo
                        Layout.fillWidth: true
                        model: ["auto", "omarchy", "wayland", "none"]
                        currentIndex: Math.max(0, model.indexOf(backend.osdBackend))
                        onActivated: backend.osdBackend = currentText
                    }

                    Label { text: "Overlay position (Wayland OSD)"; color: theme.muted; font.pixelSize: 12 }
                    ComboBox {
                        Layout.fillWidth: true
                        model: ["bottom-center", "top-center", "top-right", "bottom-right"]
                        currentIndex: Math.max(0, model.indexOf(backend.osdPosition))
                        onActivated: backend.osdPosition = currentText
                    }

                    Label { text: "Overlay scale (" + Math.round(backend.osdScale * 100) + "%)"; color: theme.muted; font.pixelSize: 12 }
                    Slider {
                        Layout.fillWidth: true
                        from: 0.75; to: 1.75; stepSize: 0.05
                        value: backend.osdScale
                        onMoved: backend.osdScale = value
                    }

                    Label { text: "Auto-dismiss (" + backend.osdDurationMs + " ms)"; color: theme.muted; font.pixelSize: 12 }
                    Slider {
                        Layout.fillWidth: true
                        from: 400; to: 3000; stepSize: 100
                        value: backend.osdDurationMs
                        onMoved: backend.osdDurationMs = Math.round(value)
                    }
                }

                RowLayout {
                    Item { Layout.fillWidth: true }
                    Button {
                        text: "Preview OSD"
                        Material.roundedScale: theme.radius
                        onClicked: backend.testOsd()
                    }
                }
            }
        }

        // Device, Media & Logging Card
        Rectangle {
            Layout.fillWidth: true
            radius: theme.radius
            color: theme.surface
            border.color: theme.border
            border.width: 1
            implicitHeight: sysCol.implicitHeight + 24

            ColumnLayout {
                id: sysCol
                anchors.fill: parent
                anchors.margins: 14
                spacing: 10

                Label {
                    text: "Hardware & Advanced"
                    font.pixelSize: 15
                    font.bold: true
                    color: theme.foreground
                }

                GridLayout {
                    Layout.fillWidth: true
                    columns: 2
                    columnSpacing: 16
                    rowSpacing: 8

                    Label { text: "Touchpad device"; color: theme.muted; font.pixelSize: 12 }
                    ComboBox {
                        Layout.fillWidth: true
                        model: backend.detectedDevices
                        currentIndex: Math.max(0, backend.detectedDevices.indexOf(backend.selectedDevice))
                        onActivated: backend.selectedDevice = currentText
                    }

                    Label { text: "Log verbosity"; color: theme.muted; font.pixelSize: 12 }
                    ComboBox {
                        Layout.fillWidth: true
                        model: ["error", "warn", "info", "debug", "trace"]
                        currentIndex: Math.max(0, model.indexOf(backend.logLevel))
                        onActivated: backend.logLevel = currentText
                    }

                    Label { text: "Media skip cooldown (" + backend.mediaCooldownMs + " ms)"; color: theme.muted; font.pixelSize: 12 }
                    Slider {
                        Layout.fillWidth: true
                        from: 150; to: 1000; stepSize: 50
                        value: backend.mediaCooldownMs
                        onMoved: backend.mediaCooldownMs = Math.round(value)
                    }

                    CheckBox {
                        text: "Dry-run mode (recognize gestures without changing system settings)"
                        Layout.columnSpan: 2
                        checked: backend.dryRun
                        onToggled: backend.dryRun = checked
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10
                    Label {
                        text: "Config file: " + backend.configPath
                        font.pixelSize: 11
                        font.family: "monospace"
                        color: theme.muted
                        elide: Text.ElideMiddle
                        Layout.fillWidth: true
                    }
                    Button {
                        text: "Restore Defaults"
                        Material.roundedScale: theme.radius
                        onClicked: backend.resetDefaults()
                    }
                }
            }
        }
    }
}
