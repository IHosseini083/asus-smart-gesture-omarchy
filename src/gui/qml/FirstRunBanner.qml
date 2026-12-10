import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    signal openDiagnostics()

    readonly property bool stacked: width < 460

    radius: theme.radius
    color: Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, theme.light ? 0.10 : 0.12)
    border.color: Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.50)
    border.width: 1
    implicitHeight: layout.implicitHeight + 24

    GridLayout {
        id: layout
        anchors.fill: parent
        anchors.margins: 12
        columns: root.stacked ? 1 : 2
        columnSpacing: 14
        rowSpacing: 10

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            OmarchyIcon {
                name: "warning"
                color: theme.accent
                Layout.preferredWidth: 18
                Layout.preferredHeight: 18
                Layout.alignment: Qt.AlignTop
                Layout.topMargin: 2
            }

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
        }

        RowLayout {
            Layout.alignment: root.stacked ? Qt.AlignLeft : Qt.AlignRight | Qt.AlignVCenter
            spacing: 8

            OmarchyButton {
                visible: !backend.permissionsOk
                variant: "primary"
                compact: true
                text: "View Fix"
                onClicked: root.openDiagnostics()
            }

            OmarchyButton {
                visible: backend.permissionsOk && !backend.daemonRunning
                variant: "primary"
                compact: true
                iconName: "play"
                text: "Enable Service"
                onClicked: backend.enableAndStartService()
            }
        }
    }
}
