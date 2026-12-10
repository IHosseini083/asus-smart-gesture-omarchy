import QtQuick
import QtQuick.Controls

CheckBox {
    id: ctrl
    implicitHeight: Math.max(26, contentItem.implicitHeight + 4)
    leftPadding: 0
    rightPadding: 0
    topPadding: 2
    bottomPadding: 2
    spacing: 8
    hoverEnabled: true

    HoverHandler {
        cursorShape: ctrl.enabled ? Qt.PointingHandCursor : Qt.ForbiddenCursor
    }

    indicator: Rectangle {
        implicitWidth: 18
        implicitHeight: 18
        x: ctrl.leftPadding
        y: (ctrl.height - height) / 2
        radius: Math.min(5, Math.max(3, theme.radius - 2))
        color: ctrl.checked
               ? theme.accent
               : (ctrl.hovered
                  ? (theme.light ? Qt.rgba(0, 0, 0, 0.06) : Qt.rgba(1, 1, 1, 0.08))
                  : theme.darkBackground)
        border.width: ctrl.visualFocus ? 2 : 1
        border.color: ctrl.visualFocus
                      ? theme.accent
                      : (ctrl.checked
                         ? theme.accent
                         : (ctrl.hovered
                            ? (theme.light ? Qt.rgba(0, 0, 0, 0.35) : Qt.rgba(1, 1, 1, 0.35))
                            : (theme.light ? Qt.rgba(0, 0, 0, 0.24) : Qt.rgba(1, 1, 1, 0.24))))
        opacity: ctrl.enabled ? 1.0 : 0.45

        Behavior on color { ColorAnimation { duration: 100 } }

        OmarchyIcon {
            anchors.centerIn: parent
            width: 12
            height: 12
            visible: ctrl.checked
            name: "check"
            color: theme.accentForeground
            strokeWidth: 2.4
        }
    }

    contentItem: Label {
        text: ctrl.text
        font.pixelSize: theme.textSize
        color: ctrl.enabled ? theme.foreground : theme.muted
        verticalAlignment: Text.AlignVCenter
        leftPadding: ctrl.indicator.width + ctrl.spacing
        wrapMode: Text.Wrap
    }
}
