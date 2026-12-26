import QtQuick 2.15

/**
* Label on the left and a control on the right. All rows are aligned.
*/
Item {
  id: root

  property alias label: nameLabel.text
  default property alias content: slot.data

  width: parent ? parent.width : 0
  height: slot.childrenRect.height

  Text {
    id: nameLabel
    height: Theme.controlHeight
    width: Theme.labelWidth
    verticalAlignment: Text.AlignVCenter
    color: root.enabled ? Theme.textSecondary : Theme.textDisabled
    font.pixelSize: Theme.fontBody
    elide: Text.ElideRight
  }

  Item {
    id: slot
    anchors.left: nameLabel.right
    anchors.leftMargin: Theme.spacing
    anchors.right: parent.right
    height: childrenRect.height
  }
}
