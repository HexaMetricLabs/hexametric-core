import QtQuick 2.15

/**
* Read-only value. The numbers and the units of all rows are aligned.
*/
Item {
  id: root

  property alias label: nameLabel.text
  property string value
  property string unit
  property bool emphasized: false

  readonly property int unitWidth: 58

  width: parent ? parent.width : 0
  height: emphasized ? 28 : 20

  Accessible.role: Accessible.StaticText
  Accessible.name: label + ": " + value + " " + unit

  Text {
    id: nameLabel
    anchors.left: parent.left
    anchors.right: valueLabel.left
    anchors.rightMargin: Theme.spacing
    anchors.baseline: valueLabel.baseline
    color: root.emphasized ? Theme.text : Theme.textSecondary
    font.pixelSize: Theme.fontBody
    font.weight: root.emphasized ? Font.Medium : Font.Normal
    elide: Text.ElideRight
  }

  Text {
    id: valueLabel
    anchors.right: parent.right
    anchors.rightMargin: root.unitWidth
    anchors.verticalCenter: parent.verticalCenter
    text: root.value
    color: Theme.text
    font.pixelSize: root.emphasized ? Theme.fontHeadline : Theme.fontBody
    font.weight: root.emphasized ? Font.Medium : Font.Normal
  }

  Text {
    anchors.left: parent.right
    anchors.leftMargin: 6 - root.unitWidth
    anchors.baseline: valueLabel.baseline
    text: root.unit
    color: Theme.textSecondary
    font.pixelSize: Theme.fontBody
  }
}
