import QtQuick 2.15

/**
* Read-only value. The numbers and the units of all rows are aligned.
*/
Item {
  id: root

  property alias label: nameLabel.text
  // Empty if the value isn't known
  property string value
  property string unit
  property bool emphasized: false

  width: parent ? parent.width : 0
  height: emphasized ? 26 : 20

  Accessible.role: Accessible.StaticText
  Accessible.name: label + ": " + (value ? value + " " + unit : "not available")

  Text {
    id: nameLabel
    anchors.left: parent.left
    anchors.right: valueLabel.left
    anchors.rightMargin: Theme.spacing
    anchors.baseline: valueLabel.baseline
    color: Theme.textSecondary
    font.pixelSize: Theme.fontBody
    elide: Text.ElideRight
  }

  Text {
    id: valueLabel
    anchors.right: parent.right
    anchors.rightMargin: root.value ? 58 : 0
    anchors.verticalCenter: parent.verticalCenter
    text: root.value || "Not available"
    color: root.value ? Theme.text : Theme.textMuted
    font.pixelSize: root.emphasized && root.value ? Theme.fontResult : Theme.fontBody
    font.weight: root.emphasized && root.value ? Font.DemiBold : Font.Normal
  }

  Text {
    anchors.left: parent.right
    anchors.leftMargin: -52
    anchors.baseline: valueLabel.baseline
    visible: root.value !== ""
    text: root.unit
    color: Theme.textSecondary
    font.pixelSize: Theme.fontBody
  }
}
