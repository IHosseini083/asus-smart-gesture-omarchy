import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: root
    property string label: ""
    property string valueText: ""
    property real from: 0.0
    property real to: 1.0
    property real stepSize: 0.01
    property real value: 0.0
    signal moved(real newValue)

    spacing: 4
    Layout.fillWidth: true

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        Label {
            text: root.label
            font.pixelSize: theme.textSize
            color: root.enabled ? theme.foreground : theme.muted
            opacity: root.enabled ? 0.90 : 0.65
            elide: Text.ElideRight
            Layout.fillWidth: true
        }

        Rectangle {
            visible: root.valueText !== ""
            radius: Math.min(5, Math.max(3, theme.radius - 2))
            color: theme.darkBackground
            border.color: theme.light ? Qt.rgba(0, 0, 0, 0.10) : Qt.rgba(1, 1, 1, 0.10)
            border.width: 1
            implicitWidth: valLbl.implicitWidth + 12
            implicitHeight: 21

            Label {
                id: valLbl
                anchors.centerIn: parent
                text: root.valueText
                font.family: "monospace"
                font.pixelSize: theme.textSize - 1
                font.weight: Font.Medium
                color: root.enabled ? theme.foreground : theme.muted
            }
        }
    }

    Slider {
        id: slider
        Layout.fillWidth: true
        implicitHeight: 24
        from: root.from
        to: root.to
        stepSize: root.stepSize
        value: root.value
        hoverEnabled: true
        onMoved: root.moved(slider.value)

        HoverHandler {
            cursorShape: slider.enabled ? Qt.PointingHandCursor : Qt.ForbiddenCursor
        }

        background: Rectangle {
            x: slider.leftPadding
            y: slider.topPadding + slider.availableHeight / 2 - height / 2
            width: slider.availableWidth
            height: 4
            radius: 2
            color: theme.light ? Qt.rgba(0, 0, 0, 0.14) : Qt.rgba(1, 1, 1, 0.14)

            Rectangle {
                width: slider.visualPosition * parent.width
                height: parent.height
                radius: 2
                color: slider.enabled ? theme.accent : theme.muted
            }
        }

        handle: Rectangle {
            x: slider.leftPadding + slider.visualPosition * (slider.availableWidth - width)
            y: slider.topPadding + slider.availableHeight / 2 - height / 2
            implicitWidth: 16
            implicitHeight: 16
            radius: 8
            color: slider.enabled
                   ? (slider.pressed ? Qt.darker(theme.accent, 1.12)
                                     : (slider.hovered ? Qt.lighter(theme.accent, 1.08) : theme.accent))
                   : theme.muted
            border.width: 2
            border.color: slider.visualFocus ? theme.foreground : theme.surface

            Behavior on scale { NumberAnimation { duration: 90 } }
            scale: slider.pressed ? 1.12 : (slider.hovered ? 1.06 : 1.0)
        }
    }
}
