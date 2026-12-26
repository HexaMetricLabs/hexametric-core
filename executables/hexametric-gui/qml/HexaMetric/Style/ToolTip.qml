import QtQuick 2.15
import QtQuick.Templates 2.15 as T

/**
* Short explanation next to a control
*/
T.ToolTip {
  id: root

  x: parent ? (parent.width - implicitWidth) / 2 : 0
  y: parent ? parent.height + 6 : 0
  implicitWidth: contentItem.implicitWidth + 2 * padding
  implicitHeight: contentItem.implicitHeight + 2 * padding
  margins: 6
  padding: 6
  delay: Theme.toolTipDelay
  closePolicy: T.Popup.CloseOnEscape | T.Popup.CloseOnPressOutsideParent

  contentItem: Text {
    text: root.text
    textFormat: Text.PlainText
    color: Theme.text
    font.pixelSize: Theme.fontSmall
  }

  background: Rectangle {
    color: Theme.control
    border.color: Theme.controlBorder
    radius: Theme.radius
  }
}
