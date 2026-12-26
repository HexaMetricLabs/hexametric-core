import QtQuick 2.15

/**
* Background of everything that floats above the window, with a soft shadow
*/
Rectangle {
  id: root

  color: Theme.surfaceFloating
  radius: Theme.radius
  border.color: Theme.outlineVariant

  Repeater {
    model: 4

    Rectangle {
      z: -1
      x: -index
      y: 2 - index / 2
      width: root.width + 2 * index
      height: root.height + 2 * index
      radius: root.radius + index
      color: Theme.shadow
    }
  }
}
