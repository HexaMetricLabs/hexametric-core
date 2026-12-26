import QtQuick 2.15
import QtQuick.Controls 2.15

/**
* One line with a name on the left and a value on the right
*/
Item {
  property alias label: nameLabel.text
  property alias value: valueLabel.text

  width: parent.width
  height: 26

  Label {
    id: nameLabel
    anchors.verticalCenter: parent.verticalCenter
    color: "#A9B4C0"
  }

  Label {
    id: valueLabel
    anchors.right: parent.right
    anchors.verticalCenter: parent.verticalCenter
  }
}
