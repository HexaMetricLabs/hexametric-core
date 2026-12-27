import QtQuick 2.15
import HexaMetric.Style 1.0 as Hx

/**
* Minimize, maximize and close. This only draws them, because WindowFrame
* handles the mouse. All have the same width.
*/
Row {
  id: root

  property bool maximized

  Repeater {
    model: [
      {name: "Minimize", icon: "window-minimize"},
      {name: root.maximized ? "Restore" : "Maximize", icon: root.maximized ? "window-restore" : "window-maximize"},
      {name: "Close", icon: "window-close"}
    ]

    Rectangle {
      id: button

      readonly property bool hovered: windowFrame.hoveredButton === index
      readonly property bool down: windowFrame.pressedButton === index
      readonly property bool closes: index === 2

      width: 46
      height: root.height
      // The red of Windows
      color: closes && hovered ? "#C42B1C" : "transparent"

      Accessible.role: Accessible.Button
      Accessible.name: modelData.name
      Accessible.onPressAction: windowFrame.click(index)

      Hx.StateLayer { control: button }

      Rectangle {
        anchors.verticalCenter: parent.verticalCenter
        width: 1
        height: 20
        // Sets them apart from the toolbar
        visible: index === 0
        color: Hx.Theme.outlineVariant
      }

      Hx.Icon {
        anchors.centerIn: parent
        width: 16
        name: modelData.icon
        color: button.closes && button.hovered ? "#FFFFFF" : Hx.Theme.text
      }
    }
  }
}
