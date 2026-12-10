import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

ComboBox {
    id: ctrl
    property var displayMapper: null

    function formatItem(val) {
        if (val === undefined || val === null) return ""
        var s = String(val)
        return ctrl.displayMapper ? ctrl.displayMapper(s) : s
    }

    implicitHeight: 34
    implicitWidth: 140
    topInset: 0
    bottomInset: 0
    leftInset: 0
    rightInset: 0
    leftPadding: 11
    rightPadding: 28
    topPadding: 0
    bottomPadding: 0
    hoverEnabled: true
    font.pixelSize: theme.textSize
    Material.roundedScale: theme.radius

    HoverHandler {
        cursorShape: ctrl.enabled ? Qt.PointingHandCursor : Qt.ForbiddenCursor
    }

    background: Rectangle {
        radius: Math.min(8, theme.radius)
        color: !ctrl.enabled
               ? (theme.light ? Qt.rgba(0, 0, 0, 0.03) : Qt.rgba(1, 1, 1, 0.03))
               : (ctrl.hovered || ctrl.popup.visible
                  ? (theme.light ? Qt.rgba(0, 0, 0, 0.055) : Qt.rgba(1, 1, 1, 0.09))
                  : theme.darkBackground)
        border.width: (ctrl.visualFocus || ctrl.popup.visible) ? 1.5 : 1
        border.color: (ctrl.visualFocus || ctrl.popup.visible)
                      ? theme.accent
                      : (ctrl.hovered
                         ? (theme.light ? Qt.rgba(0, 0, 0, 0.28) : Qt.rgba(1, 1, 1, 0.28))
                         : (theme.light ? Qt.rgba(0, 0, 0, 0.16) : Qt.rgba(1, 1, 1, 0.16)))
        Behavior on border.color { ColorAnimation { duration: 100 } }
    }

    indicator: OmarchyIcon {
        x: ctrl.width - width - 9
        y: (ctrl.height - height) / 2
        width: 14
        height: 14
        name: "chevron-down"
        color: ctrl.enabled ? theme.muted : Qt.rgba(theme.muted.r, theme.muted.g, theme.muted.b, 0.5)
    }

    contentItem: Loader {
        sourceComponent: ctrl.editable ? editableComp : readonlyComp
    }

    Component {
        id: readonlyComp
        Label {
            text: ctrl.formatItem(ctrl.currentText)
            font.pixelSize: theme.textSize
            color: ctrl.enabled ? theme.foreground : theme.muted
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }
    }

    Component {
        id: editableComp
        TextInput {
            text: ctrl.editText
            font.pixelSize: theme.textSize
            color: ctrl.enabled ? theme.foreground : theme.muted
            selectionColor: theme.accent
            selectedTextColor: theme.accentForeground
            verticalAlignment: Text.AlignVCenter
            selectByMouse: true
            clip: true
            onTextEdited: ctrl.editText = text
        }
    }

    delegate: ItemDelegate {
        id: del
        required property var modelData
        required property int index
        width: ctrl.popup.width - 8
        implicitHeight: 32
        highlighted: ctrl.highlightedIndex === index
        hoverEnabled: true

        contentItem: Label {
            text: ctrl.formatItem(del.modelData)
            font.pixelSize: theme.textSize
            font.weight: ctrl.currentIndex === del.index ? Font.DemiBold : Font.Normal
            color: ctrl.currentIndex === del.index ? theme.accent : theme.foreground
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }

        background: Rectangle {
            radius: Math.min(6, theme.radius)
            color: del.highlighted
                   ? (theme.light ? Qt.rgba(0, 0, 0, 0.08) : Qt.rgba(1, 1, 1, 0.10))
                   : (ctrl.currentIndex === del.index
                      ? Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.12)
                      : "transparent")
        }
    }

    popup: Popup {
        y: ctrl.height + 4
        width: Math.max(ctrl.width, 190)
        implicitHeight: Math.min(contentItem.implicitHeight + 10, 260)
        padding: 4

        background: Rectangle {
            radius: Math.min(8, theme.radius)
            color: theme.surfaceElevated
            border.color: theme.light ? Qt.rgba(0, 0, 0, 0.18) : Qt.rgba(1, 1, 1, 0.18)
            border.width: 1
        }

        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: ctrl.popup.visible ? ctrl.delegateModel : null
            currentIndex: ctrl.highlightedIndex
            spacing: 2
            ScrollBar.vertical: OmarchyScrollBar {}
        }
    }
}
