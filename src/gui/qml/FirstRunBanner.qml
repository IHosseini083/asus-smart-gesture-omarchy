import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Rectangle {
    id: root
    signal openDiagnostics()

    radius: theme.radius
    color: Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.14)
    border.color: theme.accent
    border.width: 1
    implicitHeight: layout.implicitHeight + 24

    RowLayout {
        id: layout
        anchors.fill: parent
        anchors.margins: 12
        spacing: 12

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4

            Label {
                text: !backend.permissionsOk
                      ? "Finish Touchpad Permission Setup"
                      : (!backend.daemonRunning ? "Enable Background Gesture Service" : "Ready to Calibrate")
                font.pixelSize: 14
                font.bold: true
                color: theme.foreground
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }

            Label {
                text: !backend.permissionsOk
                      ? "Your touchpad was detected, but read access requires the seat-scoped udev rule (install via scripts/install.sh or PKGBUILD)."
                      : "Start the unprivileged user service so edge gestures work automatically on login."
                font.pixelSize: 12
                color: theme.muted
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
        }

        RowLayout {
            spacing: 8

            Button {
                id: viewFixBtn
                visible: !backend.permissionsOk
                text: "View Fix"
                background: Rectangle {
                    radius: theme.radius
                    color: viewFixBtn.hovered ? theme.accent : theme.surfaceElevated
                    border.color: theme.accent
                    border.width: 1
                }
                contentItem: Label {
                    text: viewFixBtn.text
                    color: viewFixBtn.hovered ? theme.accentForeground : theme.foreground
                    font.weight: Font.Medium
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    leftPadding: 12
                    rightPadding: 12
                }
                onClicked: root.openDiagnostics()
            }

            Button {
                id: firstRunEnableBtn
                visible: backend.permissionsOk && !backend.daemonRunning
                text: "Enable Service"
                background: Rectangle {
                    radius: theme.radius
                    color: theme.accent
                }
                contentItem: Label {
                    text: firstRunEnableBtn.text
                    color: theme.accentForeground
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    font.weight: Font.DemiBold
                    leftPadding: 12
                    rightPadding: 12
                }
                onClicked: backend.enableAndStartService()
            }
        }
    }
}
