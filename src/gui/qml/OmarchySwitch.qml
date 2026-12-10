import QtQuick
import QtQuick.Controls

Switch {
    id: ctrl
    implicitHeight: 28
    leftPadding: 0
    rightPadding: 0
    topPadding: 0
    bottomPadding: 0
    spacing: text !== "" ? 8 : 0
    hoverEnabled: true

    HoverHandler {
        cursorShape: ctrl.enabled ? Qt.PointingHandCursor : Qt.ForbiddenCursor
    }

    indicator: Rectangle {
        implicitWidth: 40
        implicitHeight: 22
        x: ctrl.leftPadding
        y: (ctrl.height - height) / 2
        radius: 11
        color: ctrl.checked
               ? theme.accent
               : (ctrl.hovered
                  ? (theme.light ? Qt.rgba(0, 0, 0, 0.22) : Qt.rgba(1, 1, 1, 0.20))
                  : (theme.light ? Qt.rgba(0, 0, 0, 0.16) : Qt.rgba(1, 1, 1, 0.14)))
        border.width: ctrl.visualFocus ? 2 : 1
        border.color: ctrl.visualFocus
                      ? theme.accent
                      : (ctrl.checked
                         ? theme.accent
                         : (theme.light ? Qt.rgba(0, 0, 0, 0.22) : Qt.rgba(1, 1, 1, 0.22)))
        opacity: ctrl.enabled ? 1.0 : 0.45

        Behavior on color { ColorAnimation { duration: 120 } }

        Rectangle {
            x: ctrl.checked ? parent.width - width - 3 : 3
            anchors.verticalCenter: parent.verticalCenter
            width: 16
            height: 16
            radius: 8
            color: ctrl.checked ? theme.accentForeground : (theme.light ? "#ffffff" : theme.foreground)
            Behavior on x { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
        }
    }

    contentItem: Label {
        visible: ctrl.text !== ""
        text: ctrl.text
        font.pixelSize: theme.textSize
        color: ctrl.enabled ? theme.foreground : theme.muted
        verticalAlignment: Text.AlignVCenter
        leftPadding: ctrl.indicator.width + ctrl.spacing
        elide: Text.ElideRight
    }
}
