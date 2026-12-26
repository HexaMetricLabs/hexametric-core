import QtQuick 2.15
import QtQuick.Templates 2.15 as T

/**
* Text field with a search icon and a button to clear it
*/
T.TextField {
  id: root

  implicitWidth: 120
  implicitHeight: 36
  leftPadding: 36
  rightPadding: 36
  verticalAlignment: TextInput.AlignVCenter
  selectByMouse: true
  hoverEnabled: true
  color: enabled ? Theme.text : Theme.textDisabled
  selectionColor: Theme.primaryContainer
  selectedTextColor: Theme.textOnPrimaryContainer
  font.pixelSize: Theme.fontBody

  background: FieldFrame { control: root }

  Icon {
    x: Theme.controlPadding
    anchors.verticalCenter: parent.verticalCenter
    name: "search"
    color: Theme.textSecondary
  }

  Text {
    anchors.fill: parent
    anchors.leftMargin: root.leftPadding
    anchors.rightMargin: root.rightPadding
    visible: root.text === ""
    verticalAlignment: Text.AlignVCenter
    text: root.placeholderText
    color: Theme.textMuted
    font.pixelSize: Theme.fontBody
    elide: Text.ElideRight
  }

  Button {
    anchors.right: parent.right
    anchors.rightMargin: 4
    anchors.verticalCenter: parent.verticalCenter
    implicitHeight: Theme.controlHeightSmall
    leftPadding: 5
    visible: root.text !== ""
    focusPolicy: Qt.NoFocus
    iconName: "close"
    toolTip: "Clear the search"
    onClicked: root.clear()
  }
}
