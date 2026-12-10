import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    readonly property bool narrowCheck: scroll.availableWidth < 520
    readonly property color hairline: theme.light ? Qt.rgba(0, 0, 0, 0.10) : Qt.rgba(1, 1, 1, 0.08)
    readonly property color stateColor: backend.daemonRunning
                                        ? (backend.daemonPaused ? theme.warning : theme.success)
                                        : theme.danger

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

            // Service Control Card
            OmarchySectionCard {
                Layout.fillWidth: true
                implicitHeight: svcCol.implicitHeight + 30

                ColumnLayout {
                    id: svcCol
                    anchors.fill: parent
                    anchors.margins: 15
                    spacing: 12

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2

                            Label {
                                text: "Background Service (systemd --user)"
                                font.pixelSize: theme.textSize + 2
                                font.weight: Font.DemiBold
                                color: theme.foreground
                                wrapMode: Text.Wrap
                                Layout.fillWidth: true
                            }
                            Label {
                                text: backend.hardwareSummary
                                font.pixelSize: theme.textSize - 1
                                color: theme.muted
                                wrapMode: Text.Wrap
                                Layout.fillWidth: true
                            }
                        }

                        // Tinted semantic status badge with high-contrast text
                        Rectangle {
                            radius: Math.min(6, theme.radius)
                            color: Qt.rgba(root.stateColor.r, root.stateColor.g, root.stateColor.b, theme.light ? 0.15 : 0.18)
                            border.color: Qt.rgba(root.stateColor.r, root.stateColor.g, root.stateColor.b, 0.65)
                            border.width: 1
                            implicitWidth: badgeRow.implicitWidth + 16
                            implicitHeight: 24
                            Layout.alignment: Qt.AlignTop

                            RowLayout {
                                id: badgeRow
                                anchors.centerIn: parent
                                spacing: 5

                                Rectangle {
                                    Layout.preferredWidth: 6
                                    Layout.preferredHeight: 6
                                    radius: 3
                                    color: root.stateColor
                                }
                                Label {
                                    text: backend.daemonRunning
                                          ? (backend.daemonPaused ? "PAUSED" : "RUNNING")
                                          : "STOPPED"
                                    font.pixelSize: 10
                                    font.bold: true
                                    color: root.stateColor
                                }
                            }
                        }
                    }

                    Flow {
                        Layout.fillWidth: true
                        spacing: 8

                        OmarchyButton {
                            compact: true
                            variant: backend.daemonRunning ? "secondary" : "primary"
                            iconName: "play"
                            text: "Enable & Start"
                            onClicked: backend.enableAndStartService()
                        }
                        OmarchyButton {
                            compact: true
                            iconName: "refresh"
                            text: "Restart"
                            onClicked: backend.restartService()
                        }
                        OmarchyButton {
                            compact: true
                            variant: "danger"
                            iconName: "stop"
                            text: "Stop"
                            onClicked: backend.stopService()
                        }
                        OmarchyButton {
                            compact: true
                            variant: "subtle"
                            iconName: "refresh"
                            text: "Re-check"
                            onClicked: backend.refreshDiagnostics()
                        }
                        OmarchyButton {
                            compact: true
                            variant: "subtle"
                            iconName: "copy"
                            text: "Copy Report"
                            onClicked: backend.copyDiagnosticsToClipboard()
                        }
                    }
                }
            }

            // System Compatibility Checks Card
            OmarchySectionCard {
                Layout.fillWidth: true
                implicitHeight: checksCol.implicitHeight + 30

                ColumnLayout {
                    id: checksCol
                    anchors.fill: parent
                    anchors.margins: 15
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
                            id: checkCard
                            required property var modelData
                            readonly property color checkColor: modelData.ok
                                                                ? theme.success
                                                                : (modelData.advisory ? theme.warning : theme.danger)

                            Layout.fillWidth: true
                            radius: Math.min(6, theme.radius)
                            color: theme.darkBackground
                            border.color: modelData.ok
                                          ? root.hairline
                                          : Qt.rgba(checkColor.r, checkColor.g, checkColor.b, 0.55)
                            border.width: 1
                            implicitHeight: itemCol.implicitHeight + 20

                            ColumnLayout {
                                id: itemCol
                                anchors.fill: parent
                                anchors.margins: 10
                                spacing: 5

                                GridLayout {
                                    Layout.fillWidth: true
                                    columns: root.narrowCheck ? 1 : 2
                                    columnSpacing: 12
                                    rowSpacing: 4

                                    RowLayout {
                                        spacing: 8

                                        Rectangle {
                                            radius: 4
                                            color: Qt.rgba(checkCard.checkColor.r, checkCard.checkColor.g, checkCard.checkColor.b, 0.16)
                                            border.color: Qt.rgba(checkCard.checkColor.r, checkCard.checkColor.g, checkCard.checkColor.b, 0.45)
                                            border.width: 1
                                            implicitWidth: 46
                                            implicitHeight: 20

                                            Label {
                                                anchors.centerIn: parent
                                                text: checkCard.modelData.ok
                                                      ? "PASS"
                                                      : (checkCard.modelData.advisory ? "WARN" : "FAIL")
                                                font.pixelSize: 10
                                                font.bold: true
                                                color: checkCard.checkColor
                                            }
                                        }

                                        Label {
                                            text: checkCard.modelData.name
                                            font.pixelSize: theme.textSize
                                            font.family: "monospace"
                                            font.weight: Font.DemiBold
                                            color: theme.foreground
                                        }
                                    }

                                    Label {
                                        text: checkCard.modelData.detail
                                        font.pixelSize: theme.textSize
                                        color: theme.muted
                                        wrapMode: Text.Wrap
                                        Layout.fillWidth: true
                                    }
                                }

                                Label {
                                    visible: !checkCard.modelData.ok && checkCard.modelData.remediation !== ""
                                    text: "Fix: " + checkCard.modelData.remediation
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

            // About, GitHub Repository & Update Check Card
            OmarchySectionCard {
                Layout.fillWidth: true
                implicitHeight: aboutCol.implicitHeight + 30

                ColumnLayout {
                    id: aboutCol
                    anchors.fill: parent
                    anchors.margins: 15
                    spacing: 10

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2

                            Label {
                                text: "About & Updates"
                                font.pixelSize: theme.textSize + 2
                                font.weight: Font.DemiBold
                                color: theme.foreground
                            }
                            Label {
                                text: "ASUS Smart Gesture v" + backend.appVersion + " · " + backend.updateMessage
                                font.pixelSize: theme.textSize - 1
                                color: backend.updateState === "error"
                                       ? theme.danger
                                       : (backend.updateState === "available" ? theme.accent : theme.muted)
                                wrapMode: Text.Wrap
                                Layout.fillWidth: true
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        radius: Math.min(6, theme.radius)
                        color: theme.darkBackground
                        border.color: root.hairline
                        border.width: 1
                        implicitHeight: 32

                        Label {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 10
                            verticalAlignment: Text.AlignVCenter
                            text: backend.repoUrl
                            font.family: "monospace"
                            font.pixelSize: theme.textSize - 1
                            color: theme.accent
                            elide: Text.ElideMiddle
                        }
                    }

                    Flow {
                        Layout.fillWidth: true
                        spacing: 8

                        OmarchyButton {
                            compact: true
                            variant: backend.updateState === "available" ? "secondary" : "primary"
                            iconName: "refresh"
                            enabled: backend.updateState !== "checking"
                            text: backend.updateState === "checking" ? "Checking..." : "Check for Updates"
                            onClicked: backend.checkForUpdates()
                        }

                        OmarchyButton {
                            visible: backend.updateState === "available"
                            compact: true
                            variant: "primary"
                            iconName: "external"
                            text: "Open v" + backend.latestVersion + " Release"
                            onClicked: backend.openLatestRelease()
                        }

                        OmarchyButton {
                            compact: true
                            iconName: "github"
                            text: "Open GitHub"
                            onClicked: backend.openGitHubRepo()
                        }
                    }
                }
            }
        }
    }
}
