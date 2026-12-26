import QtQuick 2.15
import QtQuick.Templates 2.15 as T

/**
* Short explanation next to a control
*/
T.ToolTip {
  id: root

  property string shortcut

  x: parent ? (parent.width - implicitWidth) / 2 : 0
  y: parent ? parent.height + 6 : 0
  implicitWidth: contentItem.implicitWidth + 2 * horizontalPadding
  implicitHeight: contentItem.implicitHeight + 2 * verticalPadding
  margins: 6
  horizontalPadding: 8
  verticalPadding: 5
  delay: Theme.toolTipDelay
  closePolicy: T.Popup.CloseOnEscape | T.Popup.CloseOnPressOutsideParent

  enter: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.durationShort } }

  contentItem: Row {
    spacing: Theme.spacing

    Text {
      text: root.text
      textFormat: Text.PlainText
      color: Theme.textOnInverse
      font.pixelSize: Theme.fontSmall
    }

    Text {
      visible: text !== ""
      text: root.shortcut
      color: Theme.textOnInverse
      opacity: 0.7
      font.pixelSize: Theme.fontSmall
    }
  }

  background: Rectangle {
    color: Theme.inverseSurface
    radius: Theme.radiusSmall
  }
}
