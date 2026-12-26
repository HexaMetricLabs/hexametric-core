import QtQuick 2.15
import HexaMetric.Style 1.0 as Hx

/**
* What is selected, with a picture and a button to select something else
*/
Rectangle {
  id: root

  property alias title: titleLabel.text
  property alias titleElide: titleLabel.elide
  property alias detail: detailLabel.text
  property alias action: button.text
  property alias actionToolTip: button.toolTip
  property alias actionShortcut: button.shortcut
  // Without one, text that is cut is shown in full
  property string toolTip: titleLabel.truncated || detailLabel.truncated ? title + "\n" + detail : ""
  property bool error: false
  default property alias picture: pictureFrame.data

  signal actionTriggered()

  width: parent ? parent.width : 0
  height: 52
  radius: Hx.Theme.radius
  color: Hx.Theme.surfaceContainer

  Item {
    id: pictureFrame
    x: Hx.Theme.controlPadding
    anchors.verticalCenter: parent.verticalCenter
    width: 32
    height: 32
  }

  Column {
    anchors.left: pictureFrame.right
    anchors.leftMargin: Hx.Theme.controlPadding
    anchors.right: button.left
    anchors.rightMargin: Hx.Theme.spacingSmall
    anchors.verticalCenter: parent.verticalCenter
    spacing: 2

    Text {
      id: titleLabel
      width: parent.width
      color: Hx.Theme.text
      font.pixelSize: Hx.Theme.fontBody
      font.weight: Font.Medium
      elide: Text.ElideRight
    }

    Text {
      id: detailLabel
      width: parent.width
      color: root.error ? Hx.Theme.error : Hx.Theme.textSecondary
      font.pixelSize: Hx.Theme.fontSmall
      elide: Text.ElideRight
    }
  }

  HoverHandler { id: hover }

  Hx.ToolTip {
    visible: root.toolTip !== "" && hover.hovered && !button.hovered
    text: root.toolTip
  }

  Hx.Button {
    id: button
    anchors.right: parent.right
    anchors.rightMargin: Hx.Theme.spacingSmall
    anchors.verticalCenter: parent.verticalCenter
    leftPadding: 8
    highlighted: true
    onClicked: root.actionTriggered()
  }
}
