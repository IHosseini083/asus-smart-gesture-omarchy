import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    property int from: 0
    property int to: 100
    property int stepSize: 5
    property int value: 100
    property string suffix: "%"
    signal valueModified(int newValue)

    implicitWidth: 112
    implicitHeight: 34
    radius: Math.min(8, theme.radius)
    color: theme.darkBackground
    border.width: activeFocus ? 1.5 : 1
    border.color: activeFocus
                  ? theme.accent
                  : (theme.light ? Qt.rgba(0, 0, 0, 0.16) : Qt.rgba(1, 1, 1, 0.16))
    focus: true
    activeFocusOnTab: true

    function stepBy(delta) {
        if (!enabled) return
        var next = Math.max(from, Math.min(to, value + delta))
        if (next !== value) {
            valueModified(next)
        }
    }

    Keys.onUpPressed: stepBy(stepSize)
    Keys.onRightPressed: stepBy(stepSize)
    Keys.onDownPressed: stepBy(-stepSize)
    Keys.onLeftPressed: stepBy(-stepSize)

    RowLayout {
        anchors.fill: parent
        anchors.margins: 2
        spacing: 0

        OmarchyButton {
            variant: "ghost"
            iconOnly: true
            iconName: "minus"
            iconSize: 13
            compact: true
            enabled: root.enabled && root.value > root.from
            Layout.preferredWidth: 28
            Layout.fillHeight: true
            onClicked: root.stepBy(-root.stepSize)
        }

        Label {
            Layout.fillWidth: true
            Layout.fillHeight: true
            text: root.value + root.suffix
            font.family: "monospace"
            font.pixelSize: theme.textSize
            font.weight: Font.Medium
            color: root.enabled ? theme.foreground : theme.muted
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }

        OmarchyButton {
            variant: "ghost"
            iconOnly: true
            iconName: "plus"
            iconSize: 13
            compact: true
            enabled: root.enabled && root.value < root.to
            Layout.preferredWidth: 28
            Layout.fillHeight: true
            onClicked: root.stepBy(root.stepSize)
        }
    }
}
