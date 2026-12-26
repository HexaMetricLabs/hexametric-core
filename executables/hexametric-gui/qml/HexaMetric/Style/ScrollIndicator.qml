import QtQuick 2.15
import QtQuick.Templates 2.15 as T

/**
* Thin scroll bar that is only visible if there is something to scroll
*/
T.ScrollBar {
  id: root

  implicitWidth: 10
  padding: 2
  minimumSize: 0.1
  policy: size < 1 ? T.ScrollBar.AlwaysOn : T.ScrollBar.AlwaysOff
  visible: policy === T.ScrollBar.AlwaysOn

  contentItem: Rectangle {
    implicitWidth: 6
    radius: 3
    color: root.pressed || root.hovered ? Theme.controlBorderHover : Theme.controlBorder
  }
}
