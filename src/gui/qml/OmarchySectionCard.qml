import QtQuick

Rectangle {
    id: card
    property bool highlighted: false
    property int contentPadding: 16

    radius: theme.radius
    color: theme.surface
    border.color: highlighted
                  ? theme.accent
                  : (theme.light ? Qt.rgba(0, 0, 0, 0.11) : Qt.rgba(1, 1, 1, 0.09))
    border.width: highlighted ? 1.5 : 1
    Behavior on border.color { ColorAnimation { duration: 120 } }
}
