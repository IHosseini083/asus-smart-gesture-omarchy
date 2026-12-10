import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Button {
    id: ctrl
    // "primary" | "secondary" | "subtle" | "ghost" | "danger"
    property string variant: "secondary"
    property bool active: false
    property bool compact: false
    property bool iconOnly: false
    property string iconName: ""
    property int iconSize: compact ? 13 : 15
    property color indicatorColor: "transparent"
    property string tooltipText: ""

    readonly property bool isPrimaryFill: variant === "primary"
    readonly property bool isActiveTonal: active && variant !== "primary"

    implicitHeight: compact ? 30 : 34
    implicitWidth: iconOnly ? implicitHeight : Math.max(implicitHeight, contentRow.implicitWidth + leftPadding + rightPadding)
    topInset: 0
    bottomInset: 0
    leftInset: 0
    rightInset: 0
    leftPadding: iconOnly ? 0 : (compact ? 11 : 14)
    rightPadding: iconOnly ? 0 : (compact ? 11 : 14)
    topPadding: 0
    bottomPadding: 0
    hoverEnabled: true

    readonly property color contentColor: {
        if (!ctrl.enabled) return theme.muted
        if (ctrl.isPrimaryFill) return theme.accentForeground
        if (ctrl.variant === "danger") return theme.danger
        if (ctrl.isActiveTonal) return theme.foreground
        return theme.foreground
    }

    HoverHandler {
        cursorShape: ctrl.enabled ? Qt.PointingHandCursor : Qt.ForbiddenCursor
    }

    ToolTip.visible: ctrl.tooltipText !== "" && ctrl.hovered
    ToolTip.delay: 450
    ToolTip.text: ctrl.tooltipText

    background: Rectangle {
        radius: Math.min(8, theme.radius)
        color: {
            if (!ctrl.enabled) {
                return theme.light
                       ? Qt.rgba(0, 0, 0, 0.03)
                       : Qt.rgba(1, 1, 1, 0.03)
            }
            if (ctrl.isPrimaryFill) {
                return ctrl.down ? Qt.darker(theme.accent, 1.16)
                                 : (ctrl.hovered ? Qt.lighter(theme.accent, 1.07) : theme.accent)
            }
            if (ctrl.isActiveTonal) {
                return ctrl.down
                       ? Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, theme.light ? 0.24 : 0.28)
                       : (ctrl.hovered
                          ? Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, theme.light ? 0.19 : 0.23)
                          : Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, theme.light ? 0.14 : 0.18))
            }
            if (ctrl.variant === "danger") {
                return ctrl.down
                       ? Qt.rgba(theme.danger.r, theme.danger.g, theme.danger.b, 0.28)
                       : (ctrl.hovered
                          ? Qt.rgba(theme.danger.r, theme.danger.g, theme.danger.b, 0.20)
                          : Qt.rgba(theme.danger.r, theme.danger.g, theme.danger.b, 0.11))
            }
            if (ctrl.variant === "ghost") {
                return ctrl.down
                       ? (theme.light ? Qt.rgba(0, 0, 0, 0.12) : Qt.rgba(1, 1, 1, 0.14))
                       : (ctrl.hovered
                          ? (theme.light ? Qt.rgba(0, 0, 0, 0.07) : Qt.rgba(1, 1, 1, 0.09))
                          : "transparent")
            }
            if (ctrl.variant === "subtle") {
                return ctrl.down
                       ? (theme.light ? Qt.rgba(0, 0, 0, 0.11) : Qt.rgba(1, 1, 1, 0.14))
                       : (ctrl.hovered
                          ? (theme.light ? Qt.rgba(0, 0, 0, 0.07) : Qt.rgba(1, 1, 1, 0.09))
                          : (theme.light ? Qt.rgba(0, 0, 0, 0.04) : Qt.rgba(1, 1, 1, 0.05)))
            }
            // "secondary" default: distinct tactile surface with crisp hairline border
            return ctrl.down
                   ? (theme.light ? Qt.rgba(0, 0, 0, 0.11) : Qt.rgba(1, 1, 1, 0.15))
                   : (ctrl.hovered
                      ? (theme.light ? Qt.rgba(0, 0, 0, 0.065) : Qt.rgba(1, 1, 1, 0.10))
                      : (theme.light ? Qt.rgba(0, 0, 0, 0.03) : Qt.rgba(1, 1, 1, 0.06)))
        }

        border.width: {
            if (ctrl.visualFocus) return 2
            if (ctrl.isPrimaryFill || ctrl.variant === "ghost" || ctrl.variant === "subtle") {
                return ctrl.isActiveTonal ? 1 : 0
            }
            return 1
        }
        border.color: {
            if (ctrl.visualFocus) return theme.accent
            if (!ctrl.enabled) return theme.light ? Qt.rgba(0, 0, 0, 0.08) : Qt.rgba(1, 1, 1, 0.07)
            if (ctrl.isActiveTonal) return Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.72)
            if (ctrl.variant === "danger") return Qt.rgba(theme.danger.r, theme.danger.g, theme.danger.b, ctrl.hovered ? 0.80 : 0.50)
            return ctrl.hovered
                   ? (theme.light ? Qt.rgba(0, 0, 0, 0.28) : Qt.rgba(1, 1, 1, 0.28))
                   : (theme.light ? Qt.rgba(0, 0, 0, 0.15) : Qt.rgba(1, 1, 1, 0.16))
        }

        Behavior on color { ColorAnimation { duration: 100 } }
        Behavior on border.color { ColorAnimation { duration: 100 } }

        // Corner status badge when iconOnly + indicatorColor is set (keeps icon dead-center)
        Rectangle {
            visible: ctrl.iconOnly && ctrl.indicatorColor.a > 0.01
            width: 8
            height: 8
            radius: 4
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.topMargin: 4
            anchors.rightMargin: 4
            color: ctrl.indicatorColor
            border.color: theme.darkerBackground
            border.width: 1.5
        }
    }

    contentItem: RowLayout {
        id: contentRow
        spacing: ctrl.iconOnly ? 0 : 6

        Item { Layout.fillWidth: true }

        Rectangle {
            visible: !ctrl.iconOnly && ctrl.indicatorColor.a > 0.01
            Layout.preferredWidth: 7
            Layout.preferredHeight: 7
            Layout.alignment: Qt.AlignVCenter
            radius: 3.5
            color: ctrl.indicatorColor
        }

        OmarchyIcon {
            visible: ctrl.iconName !== ""
            name: ctrl.iconName
            color: ctrl.isActiveTonal ? theme.accent : ctrl.contentColor
            Layout.preferredWidth: ctrl.iconSize
            Layout.preferredHeight: ctrl.iconSize
            Layout.alignment: Qt.AlignVCenter
        }

        Label {
            visible: !ctrl.iconOnly && ctrl.text !== ""
            text: ctrl.text
            font.pixelSize: ctrl.compact ? (theme.textSize - 1) : theme.textSize
            font.weight: (ctrl.isPrimaryFill || ctrl.isActiveTonal) ? Font.DemiBold : Font.Medium
            color: ctrl.contentColor
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
            Layout.maximumWidth: Math.max(24, ctrl.width - ctrl.leftPadding - ctrl.rightPadding
                                              - (ctrl.iconName !== "" ? (ctrl.iconSize + 6) : 0)
                                              - (ctrl.indicatorColor.a > 0.01 ? 13 : 0))
        }

        Item { Layout.fillWidth: true }
    }
}
