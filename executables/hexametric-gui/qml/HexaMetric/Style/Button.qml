import QtQuick 2.15
import QtQuick.Templates 2.15 as T

/**
* Flat button with an optional icon and tool tip
*/
T.Button {
  id: root

  property string iconName
  // Shown in the tool tip, together with the shortcut
  property string toolTip
  property string shortcut
  // Without a border, for tool bars
  property bool quiet: false
  property int elide: Text.ElideRight
  property int alignment: Qt.AlignHCenter

  readonly property color foreground: !enabled ? Theme.textDisabled
                                               : checked ? Theme.textOnAccent : Theme.text

  implicitWidth: Math.max(implicitHeight, contentItem.implicitWidth + leftPadding + rightPadding)
  implicitHeight: Theme.controlHeight
  leftPadding: text ? 10 : 6
  rightPadding: leftPadding
  spacing: 6
  hoverEnabled: true
  font.pixelSize: Theme.fontBody

  Accessible.name: text || toolTip
  Accessible.description: toolTip

  contentItem: Item {
    implicitWidth: icon.width + label.implicitWidth + (icon.visible && label.visible ? root.spacing : 0)

    Icon {
      id: icon
      anchors.verticalCenter: parent.verticalCenter
      x: root.alignment === Qt.AlignLeft ? 0 : (parent.width - Math.min(parent.width, parent.implicitWidth)) / 2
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
      elide: root.elide
    }
  }

  background: Rectangle {
    radius: Theme.radius
    color: !root.enabled ? "transparent"
                         : root.checked ? Theme.accentFill
                                        : root.down ? Theme.controlPressed
                                                    : root.hovered ? Theme.controlHover
                                                                   : root.quiet ? "transparent" : Theme.control
    border.width: root.visualFocus ? 2 : root.quiet ? 0 : 1
    border.color: root.visualFocus ? Theme.accent : root.enabled ? Theme.controlBorder : Theme.separator
  }

  ToolTip {
    visible: root.hovered && root.toolTip !== ""
    text: root.toolTip + (root.shortcut ? "  (" + root.shortcut + ")" : "")
  }
}
