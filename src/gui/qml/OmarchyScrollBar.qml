import QtQuick
import QtQuick.Controls

ScrollBar {
    id: sb
    orientation: Qt.Vertical
    policy: ScrollBar.AsNeeded
    hoverEnabled: true
    padding: 0
    implicitWidth: 6

    anchors.top: parent ? parent.top : undefined
    anchors.bottom: parent ? parent.bottom : undefined
    anchors.right: parent ? parent.right : undefined

    readonly property bool activeHighlight: sb.pressed || sb.hovered || sb.active

    HoverHandler {
        cursorShape: sb.size < 1.0 ? Qt.PointingHandCursor : Qt.ArrowCursor
    }

    background: Item {}

    contentItem: Item {
        implicitWidth: 6
        implicitHeight: 36

        Rectangle {
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.horizontalCenter: parent.horizontalCenter
            width: (sb.hovered || sb.pressed) ? 5 : 3
            radius: width / 2
            color: sb.pressed
                   ? theme.accent
                   : (sb.hovered
                      ? (theme.light ? Qt.rgba(0, 0, 0, 0.45) : Qt.rgba(1, 1, 1, 0.45))
                      : (theme.light ? Qt.rgba(0, 0, 0, 0.25) : Qt.rgba(1, 1, 1, 0.24)))
            opacity: sb.size < 1.0 ? (sb.activeHighlight ? 0.95 : 0.65) : 0.0

            Behavior on width { NumberAnimation { duration: 110; easing.type: Easing.OutCubic } }
            Behavior on opacity { NumberAnimation { duration: 150 } }
            Behavior on color { ColorAnimation { duration: 100 } }
        }
    }
}
