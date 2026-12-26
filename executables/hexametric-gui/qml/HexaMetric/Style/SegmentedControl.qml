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
  // With a frame, to match the inputs of a form
  property bool outlined: false

  signal activated(int index)

  spacing: 2
  padding: outlined ? 2 : 0
  Accessible.role: Accessible.Grouping
  Accessible.name: name

  // A Row leaves out empty items, so this one stays behind the buttons
  Item {
    visible: root.outlined

    Rectangle {
      width: root.width
      height: root.height
      radius: Theme.radius
      color: "transparent"
      border.color: Theme.outline
    }
  }

  Repeater {
    model: root.options

    Button {
      implicitHeight: root.buttonHeight - 2 * root.padding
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
