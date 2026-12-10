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

        // Service Control Card
        Rectangle {
            Layout.fillWidth: true
            radius: theme.radius
            color: theme.surface
            border.color: theme.border
            border.width: 1
            implicitHeight: svcCol.implicitHeight + 24

            ColumnLayout {
                id: svcCol
                anchors.fill: parent
                anchors.margins: 14
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: "Background Service (systemd --user)"
                        font.pixelSize: 15
                        font.bold: true
                        color: theme.foreground
                        Layout.fillWidth: true
                    }
                    Rectangle {
                        radius: 10
                        color: backend.daemonRunning
                               ? (backend.daemonPaused ? theme.warning : theme.success)
                               : theme.danger
                        implicitWidth: badgeLbl.implicitWidth + 16
                        implicitHeight: 22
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

                Label {
                    text: backend.hardwareSummary
                    font.pixelSize: 12
                    color: theme.muted
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }

                RowLayout {
                    spacing: 8

                    Button {
                        id: enableSvcBtn
                        text: "Enable & Start"
                        highlighted: !backend.daemonRunning
                        Material.roundedScale: theme.radius
                        contentItem: Label {
                            text: enableSvcBtn.text
                            color: !backend.daemonRunning ? theme.accentForeground : theme.foreground
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: backend.enableAndStartService()
                    }
                    Button {
                        text: "Restart"
                        Material.roundedScale: theme.radius
                        onClicked: backend.restartService()
                    }
                    Button {
                        text: "Stop"
                        Material.roundedScale: theme.radius
                        onClicked: backend.stopService()
                    }
                    Button {
                        text: "Re-check System"
                        Material.roundedScale: theme.radius
                        onClicked: backend.refreshDiagnostics()
                    }
                }
            }
        }

        // System Compatibility Checks
        Rectangle {
            Layout.fillWidth: true
            radius: theme.radius
            color: theme.surface
            border.color: theme.border
            border.width: 1
            implicitHeight: checksCol.implicitHeight + 24

            ColumnLayout {
                id: checksCol
                anchors.fill: parent
                anchors.margins: 14
                spacing: 10

                Label {
                    text: "Hardware & Permission Checks"
                    font.pixelSize: 15
                    font.bold: true
                    color: theme.foreground
                }

                Repeater {
                    model: backend.diagnosticChecks

                    Rectangle {
                        required property var modelData
                        Layout.fillWidth: true
                        radius: Math.min(6, theme.radius)
                        color: theme.surfaceElevated
                        border.color: modelData.ok ? theme.border : (modelData.advisory ? theme.warning : theme.danger)
                        border.width: 1
                        implicitHeight: itemCol.implicitHeight + 16

                        ColumnLayout {
                            id: itemCol
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 4

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8
                                Label {
                                    text: modelData.ok ? "PASS" : (modelData.advisory ? "WARN" : "FAIL")
                                    font.pixelSize: 10
                                    font.bold: true
                                    color: modelData.ok ? theme.success : (modelData.advisory ? theme.warning : theme.danger)
                                }
                                Label {
                                    text: modelData.name
                                    font.pixelSize: 12
                                    font.bold: true
                                    color: theme.foreground
                                }
                                Label {
                                    text: modelData.detail
                                    font.pixelSize: 12
                                    color: theme.muted
                                    wrapMode: Text.WordWrap
                                    Layout.fillWidth: true
                                }
                            }

                            Label {
                                visible: !modelData.ok && modelData.remediation !== ""
                                text: "Fix: " + modelData.remediation
                                font.pixelSize: 11
                                color: theme.accent
                                wrapMode: Text.WordWrap
                                Layout.fillWidth: true
                            }
                        }
                    }
                }
            }
        }
    }
}
