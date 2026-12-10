import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Window {
    id: osdWin
    color: "transparent"
    flags: Qt.FramelessWindowHint | Qt.WindowDoesNotAcceptFocus | Qt.Tool
    visible: osdModel.showing
    width: Math.round(250 * osdModel.scale)
    height: Math.round(58 * osdModel.scale)

    Rectangle {
        anchors.fill: parent
        radius: Math.max(10, theme.radius + 4)
        color: Qt.rgba(theme.surface.r, theme.surface.g, theme.surface.b, 0.94)
        border.color: theme.border
        border.width: 1.5

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: Math.round(16 * osdModel.scale)
            anchors.rightMargin: Math.round(16 * osdModel.scale)
            spacing: Math.round(12 * osdModel.scale)

            Label {
                text: osdModel.iconGlyph
                font.pixelSize: Math.round(20 * osdModel.scale)
                color: theme.accent
            }

            Rectangle {
                visible: osdModel.hasProgress
                Layout.fillWidth: true
                Layout.preferredHeight: Math.round(8 * osdModel.scale)
                radius: height / 2
                color: theme.surfaceElevated

                Rectangle {
                    width: parent.width * Math.max(0, Math.min(1, osdModel.progress / 100.0))
                    height: parent.height
                    radius: parent.radius
                    color: theme.accent

                    Behavior on width { NumberAnimation { duration: 75 } }
                }
            }

            Label {
                visible: osdModel.hasProgress
                text: osdModel.progress + "%"
                font.pixelSize: Math.round(13 * osdModel.scale)
                font.bold: true
                color: theme.foreground
                Layout.preferredWidth: Math.round(38 * osdModel.scale)
                horizontalAlignment: Text.AlignRight
            }

            Label {
                visible: !osdModel.hasProgress
                text: osdModel.message
                font.pixelSize: Math.round(13 * osdModel.scale)
                font.weight: Font.Medium
                color: theme.foreground
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
        }
    }
}
