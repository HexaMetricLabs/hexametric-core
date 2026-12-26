import QtQuick 2.15
import QtQuick.Templates 2.15 as T

/**
* Action in a menu with its shortcut
*/
T.MenuItem {
  id: root

  property string shortcut

  // The menu sets the width. Long file names are cut.
  implicitWidth: 232
  implicitHeight: Theme.controlHeight
  leftPadding: Theme.controlPadding
  rightPadding: Theme.controlPadding
  hoverEnabled: true
  font.pixelSize: Theme.fontBody

  contentItem: Item {
    Text {
      anchors.left: parent.left
      anchors.right: shortcutLabel.left
      anchors.rightMargin: Theme.spacing
      anchors.verticalCenter: parent.verticalCenter
      text: root.text
      font: root.font
      color: root.enabled ? Theme.text : Theme.textDisabled
      elide: Text.ElideMiddle
    }

    Text {
      id: shortcutLabel
      anchors.right: parent.right
      anchors.verticalCenter: parent.verticalCenter
      text: root.shortcut
      color: root.enabled ? Theme.textMuted : Theme.textDisabled
      font.pixelSize: Theme.fontSmall
    }
  }

  background: Rectangle {
    radius: Theme.radiusSmall
    color: Theme.text
    opacity: !root.enabled ? 0 : root.down ? Theme.pressedOpacity : root.highlighted ? Theme.hoverOpacity : 0
  }
}
