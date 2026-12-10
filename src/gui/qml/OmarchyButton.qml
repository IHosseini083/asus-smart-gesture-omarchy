import QtQuick
import QtQuick.Controls

Button {
    id: ctrl
    property string variant: "secondary" // "primary" | "secondary" | "ghost" | "danger"
    property bool active: false

    implicitHeight: 34
    leftPadding: 14
    rightPadding: 14
    hoverEnabled: true

    background: Rectangle {
        radius: Math.min(8, theme.radius)
        color: {
            if (!ctrl.enabled) return Qt.rgba(theme.foreground.r, theme.foreground.g, theme.foreground.b, 0.03)
            if (ctrl.variant === "primary" || ctrl.active) {
                return ctrl.down ? Qt.darker(theme.accent, 1.15)
                                 : (ctrl.hovered ? Qt.lighter(theme.accent, 1.08) : theme.accent)
            }
            if (ctrl.variant === "danger") {
                return ctrl.hovered ? Qt.rgba(theme.danger.r, theme.danger.g, theme.danger.b, 0.22)
                                    : Qt.rgba(theme.danger.r, theme.danger.g, theme.danger.b, 0.10)
            }
            if (ctrl.variant === "ghost") {
                return ctrl.hovered ? Qt.rgba(theme.foreground.r, theme.foreground.g, theme.foreground.b, 0.08)
                                    : "transparent"
            }
            return ctrl.down ? Qt.rgba(theme.foreground.r, theme.foreground.g, theme.foreground.b, 0.14)
                             : (ctrl.hovered ? Qt.rgba(theme.foreground.r, theme.foreground.g, theme.foreground.b, 0.09)
                                             : Qt.rgba(theme.foreground.r, theme.foreground.g, theme.foreground.b, 0.04))
        }
        border.width: (ctrl.variant === "primary" || ctrl.active || ctrl.variant === "ghost") ? 0 : 1
        border.color: {
            if (ctrl.variant === "danger") return Qt.rgba(theme.danger.r, theme.danger.g, theme.danger.b, 0.55)
            return ctrl.hovered ? Qt.rgba(theme.foreground.r, theme.foreground.g, theme.foreground.b, 0.30)
                                : Qt.rgba(theme.foreground.r, theme.foreground.g, theme.foreground.b, 0.14)
        }
        Behavior on color { ColorAnimation { duration: 110 } }
    }

    contentItem: Label {
        text: ctrl.text
        font.pixelSize: theme.textSize
        font.weight: (ctrl.variant === "primary" || ctrl.active) ? Font.DemiBold : Font.Medium
        color: {
            if (!ctrl.enabled) return theme.muted
            if (ctrl.variant === "primary" || ctrl.active) return theme.accentForeground
            if (ctrl.variant === "danger") return theme.danger
            return theme.foreground
        }
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}
