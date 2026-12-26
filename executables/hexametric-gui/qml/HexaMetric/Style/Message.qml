import QtQuick 2.15

/**
* Error or note below the controls it belongs to
*/
Item {
  id: root

  property alias text: label.text
  property bool error: false

  width: parent ? parent.width : 0
  height: label.height
  visible: text !== ""

  Icon {
    id: icon
    y: -1
    visible: root.error
    name: "error"
    color: Theme.error
  }

  Text {
    id: label
    anchors.left: parent.left
    anchors.leftMargin: root.error ? icon.width + 6 : 0
    anchors.right: parent.right
    color: root.error ? Theme.error : Theme.textMuted
    font.pixelSize: root.error ? Theme.fontBody : Theme.fontSmall
    wrapMode: Text.WordWrap
  }
}
