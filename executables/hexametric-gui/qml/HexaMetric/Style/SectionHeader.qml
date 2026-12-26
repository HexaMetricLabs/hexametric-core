import QtQuick 2.15

/**
* Title of a group of controls or values, with a line above it
*/
Item {
  id: root

  property alias text: label.text
  // The first section of a column doesn't need the line
  property bool first: false

  width: parent ? parent.width : 0
  height: label.height + (first ? 0 : 2 * Theme.spacingLarge - Theme.spacing)

  Rectangle {
    y: Theme.spacing
    width: parent.width
    height: 1
    visible: !root.first
    color: Theme.separator
  }

  Text {
    id: label
    anchors.bottom: parent.bottom
    color: Theme.text
    font.pixelSize: Theme.fontBody
    font.weight: Font.DemiBold
  }
}
