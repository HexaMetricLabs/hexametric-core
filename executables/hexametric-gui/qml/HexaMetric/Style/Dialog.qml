import QtQuick 2.15
import QtQuick.Templates 2.15 as T

/**
* Dialog in the middle of the window with a title and a button to close it
*/
T.Dialog {
  id: root

  parent: T.Overlay.overlay
  x: parent ? Math.round((parent.width - width) / 2) : 0
  y: parent ? Math.round((parent.height - height) / 2) : 0
  implicitWidth: 400
  implicitHeight: header.height + contentItem.implicitHeight + bottomPadding
  modal: true
  focus: true
  leftPadding: Theme.spacingLarge
  rightPadding: Theme.spacingLarge
  bottomPadding: Theme.spacingLarge

  enter: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.durationMedium } }
  exit: Transition { NumberAnimation { property: "opacity"; from: 1; to: 0; duration: Theme.durationShort } }

  T.Overlay.modal: Rectangle { color: Theme.scrim }

  background: FloatingSurface { radius: Theme.radiusLarge }

  header: Item {
    height: 52

    Text {
      anchors.left: parent.left
      anchors.leftMargin: Theme.spacingLarge
      anchors.verticalCenter: parent.verticalCenter
      text: root.title
      color: Theme.text
      font.pixelSize: Theme.fontHeadline
      font.weight: Font.Medium
    }

    Button {
      anchors.right: parent.right
      anchors.rightMargin: Theme.spacing
      anchors.verticalCenter: parent.verticalCenter
      iconName: "close"
      toolTip: "Close"
      shortcut: "Esc"
      onClicked: root.close()
    }
  }
}
