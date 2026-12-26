import QtQuick 2.15

/**
* Explains why there is nothing to see and what to do next
*/
Column {
  id: root

  property alias iconName: icon.name
  property alias title: titleLabel.text
  property alias text: textLabel.text
  property bool error: false

  spacing: Theme.spacing

  Rectangle {
    anchors.horizontalCenter: parent.horizontalCenter
    width: 80
    height: 80
    radius: Theme.radiusLarge
    color: Theme.surfaceContainer

    Icon {
      id: icon
      anchors.centerIn: parent
      width: Theme.iconSizeLarge
      color: root.error ? Theme.error : Theme.primary
    }
  }

  Item { width: 1; height: Theme.spacingSmall }

  Text {
    id: titleLabel
    width: parent.width
    horizontalAlignment: Text.AlignHCenter
    color: Theme.text
    font.pixelSize: Theme.fontHeadline
    font.weight: Font.Medium
    wrapMode: Text.WordWrap
  }

  Text {
    id: textLabel
    width: parent.width
    horizontalAlignment: Text.AlignHCenter
    color: root.error ? Theme.error : Theme.textSecondary
    font.pixelSize: Theme.fontBody
    lineHeight: 1.25
    // Keeps what follows on whole pixels
    height: Math.ceil(implicitHeight)
    wrapMode: Text.WordWrap
  }
}
