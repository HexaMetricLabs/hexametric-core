import QtQuick 2.15
import QtQuick.Templates 2.15 as T

/**
* Button with an icon, a text or both, and a tool tip
*/
T.Button {
  id: root

  // "text" (without a background), "outlined", "tonal" or "filled"
  property string variant: "text"
  property string iconName
  // Shown in the tool tip, together with the shortcut
  property string toolTip
  property string shortcut
  // Adds an arrow, for buttons that open a menu
  property bool hasMenu: false

  readonly property color foreground: {
    if (!enabled) {
      return Theme.textDisabled
    }
    if (checked || variant === "tonal") {
      return Theme.textOnPrimaryContainer
    }
    return variant === "filled" ? Theme.textOnPrimary
                                : variant === "outlined" || highlighted ? Theme.primary : Theme.text
  }

  implicitWidth: Math.max(implicitHeight, contentItem.implicitWidth + leftPadding + rightPadding)
  implicitHeight: Theme.controlHeight
  leftPadding: text ? 12 : 7
  rightPadding: hasMenu ? 4 : leftPadding
  spacing: 6
  hoverEnabled: true
  font.pixelSize: Theme.fontBody
  font.weight: Font.Medium

  Accessible.name: text || toolTip
  Accessible.description: toolTip

  contentItem: Item {
    implicitWidth: icon.width + Math.ceil(label.implicitWidth) + (icon.visible && label.visible ? root.spacing : 0)
                   + (arrow.visible ? arrow.width : 0)

    Icon {
      id: icon
      anchors.verticalCenter: parent.verticalCenter
      x: Math.round((parent.width - Math.min(parent.width, parent.implicitWidth)) / 2)
      width: visible ? Theme.iconSize : 0
      height: Theme.iconSize
      visible: root.iconName !== ""
      name: root.iconName
      color: root.foreground
    }

    Text {
      id: label
      anchors.verticalCenter: parent.verticalCenter
      x: icon.x + icon.width + (icon.visible ? root.spacing : 0)
      width: Math.min(implicitWidth, parent.width - x)
      visible: root.text !== ""
      text: root.text
      font: root.font
      color: root.foreground
      elide: Text.ElideRight
    }

    Icon {
      id: arrow
      anchors.verticalCenter: parent.verticalCenter
      anchors.right: parent.right
      width: 14
      visible: root.hasMenu
      name: "chevron"
      color: root.foreground
    }
  }

  background: Rectangle {
    radius: Theme.radius
    color: {
      if (root.checked) {
        return Theme.primaryContainer
      }
      if (root.variant === "filled" || root.variant === "tonal") {
        return !root.enabled ? Theme.surfaceContainer
                             : root.variant === "filled" ? Theme.primary : Theme.primaryContainer
      }
      return "transparent"
    }
    border.width: root.variant === "outlined" ? 1 : 0
    border.color: root.enabled ? Theme.outline : Theme.outlineVariant

    StateLayer {
      control: root
      radius: parent.radius
      color: root.foreground
    }

    // Focus of the keyboard
    Rectangle {
      anchors.fill: parent
      anchors.margins: -2
      radius: parent.radius + 2
      visible: root.visualFocus
      color: "transparent"
      border.width: 2
      border.color: Theme.primary
    }
  }

  ToolTip {
    visible: root.hovered && !root.down && root.toolTip !== ""
    text: root.toolTip
    shortcut: root.shortcut
  }
}
