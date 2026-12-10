import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth
        clip: true

        ColumnLayout {
            width: parent.width
            spacing: 14

            // Service Control Card
            Rectangle {
                Layout.fillWidth: true
                radius: theme.radius
                color: theme.surface
                border.color: Qt.rgba(theme.border.r, theme.border.g, theme.border.b, 0.7)
                border.width: 1
                implicitHeight: svcCol.implicitHeight + 28

                ColumnLayout {
                    id: svcCol
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 10

                    RowLayout {
                        Layout.fillWidth: true
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Label {
                                text: "Background Service (systemd --user)"
                                font.pixelSize: theme.textSize + 2
                                font.weight: Font.DemiBold
                                color: theme.foreground
                            }
                            Label {
                                text: backend.hardwareSummary
                                font.pixelSize: theme.textSize - 1
                                color: theme.muted
                                wrapMode: Text.Wrap
                                Layout.fillWidth: true
                            }
                        }

                        Rectangle {
                            radius: Math.min(10, theme.radius + 4)
                            color: backend.daemonRunning
                                   ? (backend.daemonPaused ? theme.warning : theme.success)
                                   : theme.danger
                            implicitWidth: badgeLbl.implicitWidth + 18
                            implicitHeight: 24
                            Label {
                                id: badgeLbl
                                anchors.centerIn: parent
                                text: backend.daemonRunning
                                      ? (backend.daemonPaused ? "PAUSED" : "RUNNING")
                                      : "STOPPED"
                                font.pixelSize: 10
                                font.bold: true
                                color: "#111111"
                            }
                        }
                    }

                    RowLayout {
                        spacing: 8

                        OmarchyButton {
                            variant: backend.daemonRunning ? "secondary" : "primary"
                            text: "Enable & Start"
                            onClicked: backend.enableAndStartService()
                        }
                        OmarchyButton {
                            text: "Restart"
                            onClicked: backend.restartService()
                        }
                        OmarchyButton {
                            variant: "danger"
                            text: "Stop"
                            onClicked: backend.stopService()
                        }
                        Item { Layout.fillWidth: true }
                        OmarchyButton {
                            text: "Re-check"
                            onClicked: backend.refreshDiagnostics()
                        }
                        OmarchyButton {
                            text: "Copy Report"
                            onClicked: backend.copyDiagnosticsToClipboard()
                        }
                    }
                }
            }

            // System Compatibility Checks Card
            Rectangle {
                Layout.fillWidth: true
                radius: theme.radius
                color: theme.surface
                border.color: Qt.rgba(theme.border.r, theme.border.g, theme.border.b, 0.7)
                border.width: 1
                implicitHeight: checksCol.implicitHeight + 28

                ColumnLayout {
                    id: checksCol
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 10

                    Label {
                        text: "Hardware & Permission Checks"
                        font.pixelSize: theme.textSize + 2
                        font.weight: Font.DemiBold
                        color: theme.foreground
                    }

                    Repeater {
                        model: backend.diagnosticChecks

                        Rectangle {
                            required property var modelData
                            Layout.fillWidth: true
                            radius: Math.min(6, theme.radius)
                            color: theme.darkBackground
                            border.color: modelData.ok
                                          ? Qt.rgba(theme.border.r, theme.border.g, theme.border.b, 0.5)
                                          : (modelData.advisory ? theme.warning : theme.danger)
                            border.width: 1
                            implicitHeight: itemCol.implicitHeight + 18

                            ColumnLayout {
                                id: itemCol
                                anchors.fill: parent
                                anchors.margins: 10
                                spacing: 4

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 10

                                    Rectangle {
                                        radius: 4
                                        color: modelData.ok
                                               ? Qt.rgba(theme.success.r, theme.success.g, theme.success.b, 0.18)
                                               : (modelData.advisory
                                                  ? Qt.rgba(theme.warning.r, theme.warning.g, theme.warning.b, 0.18)
                                                  : Qt.rgba(theme.danger.r, theme.danger.g, theme.danger.b, 0.18))
                                        implicitWidth: 46
                                        implicitHeight: 20

                                        Label {
                                            anchors.centerIn: parent
                                            text: modelData.ok ? "PASS" : (modelData.advisory ? "WARN" : "FAIL")
                                            font.pixelSize: 10
                                            font.bold: true
                                            color: modelData.ok ? theme.success : (modelData.advisory ? theme.warning : theme.danger)
                                        }
                                    }

                                    Label {
                                        text: modelData.name
                                        font.pixelSize: theme.textSize
                                        font.family: "monospace"
                                        font.weight: Font.DemiBold
                                        color: theme.foreground
                                    }

                                    Label {
                                        text: modelData.detail
                                        font.pixelSize: theme.textSize
                                        color: theme.muted
                                        wrapMode: Text.Wrap
                                        Layout.fillWidth: true
                                    }
                                }

                                Label {
                                    visible: !modelData.ok && modelData.remediation !== ""
                                    text: "Fix: " + modelData.remediation
                                    font.pixelSize: theme.textSize - 1
                                    color: theme.accent
                                    wrapMode: Text.Wrap
                                    Layout.fillWidth: true
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
