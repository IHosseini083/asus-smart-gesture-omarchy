import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    signal openDiagnostics()

    radius: theme.radius
    color: Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.11)
    border.color: Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.55)
    border.width: 1
    implicitHeight: layout.implicitHeight + 24

    RowLayout {
        id: layout
        anchors.fill: parent
        anchors.margins: 12
        spacing: 12

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 3

            Label {
                text: !backend.permissionsOk
                      ? "Touchpad Permission Setup Needed"
                      : "Start Background Gesture Service"
                font.pixelSize: theme.textSize + 1
                font.weight: Font.DemiBold
                color: theme.foreground
                wrapMode: Text.Wrap
                Layout.fillWidth: true
            }

            Label {
                text: !backend.permissionsOk
                      ? "Your touchpad is detected, but read access requires 70-asus-smart-gesture.rules (installed via scripts/install.sh)."
                      : "Enable the unprivileged user service so edge gestures run automatically on login."
                font.pixelSize: theme.textSize - 1
                color: theme.muted
                wrapMode: Text.Wrap
                Layout.fillWidth: true
            }
        }

        OmarchyButton {
            visible: !backend.permissionsOk
            variant: "primary"
            text: "View Fix"
            onClicked: root.openDiagnostics()
        }

        OmarchyButton {
            visible: backend.permissionsOk && !backend.daemonRunning
            variant: "primary"
            text: "Enable Service"
            onClicked: backend.enableAndStartService()
        }
    }
}
