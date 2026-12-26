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

  Icon {
    id: icon
    anchors.horizontalCenter: parent.horizontalCenter
    width: 40
    color: root.error ? Theme.error : Theme.textDisabled
  }

  Item { width: 1; height: 1 }

  Text {
    id: titleLabel
    width: parent.width
    horizontalAlignment: Text.AlignHCenter
    color: Theme.text
    font.pixelSize: Theme.fontTitle
    font.weight: Font.DemiBold
    wrapMode: Text.WordWrap
  }

  Text {
    id: textLabel
    width: parent.width
    horizontalAlignment: Text.AlignHCenter
    color: Theme.textSecondary
    font.pixelSize: Theme.fontBody
    lineHeight: 1.2
    wrapMode: Text.WordWrap
  }
}
