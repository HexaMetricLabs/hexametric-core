import QtQuick 2.15

/**
* Choice between a few options that are all visible
*
* Each option has an `icon` with a `toolTip` or a `text`.
*/
Row {
  id: root

  property var options: []
  property int selectedIndex: -1
  property int buttonHeight: Theme.controlHeight
  property string name

  signal activated(int index)

  spacing: 2
  Accessible.role: Accessible.Grouping
  Accessible.name: name

  Repeater {
    model: root.options

    Button {
      implicitHeight: root.buttonHeight
      leftPadding: text ? 12 : 5
      iconName: modelData.icon || ""
      text: modelData.text || ""
      toolTip: modelData.toolTip || ""
      checked: index === root.selectedIndex
      Accessible.role: Accessible.RadioButton
      Accessible.checkable: true
      Accessible.checked: checked
      onClicked: root.activated(index)
    }
  }
}
