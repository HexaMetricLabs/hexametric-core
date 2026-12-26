import QtQuick 2.15
import QtQuick.Window 2.15
import QtQuick.Templates 2.15 as T

/**
* Column that scrolls if it is higher than the available space
*/
Flickable {
  id: root

  default property alias content: column.data

  function isInside(item) {
    for (; item; item = item.parent) {
      if (item === column) {
        return true
      }
    }
    return false
  }

  clip: true
  contentHeight: column.height + 2 * Theme.spacingLarge
  boundsBehavior: Flickable.StopAtBounds
  interactive: contentHeight > height

  T.ScrollBar.vertical: ScrollIndicator {}

  Column {
    id: column
    x: Theme.spacingLarge
    y: Theme.spacingLarge
    width: root.width - 2 * Theme.spacingLarge
    spacing: Theme.spacing
  }

  // Follow the keyboard focus
  Connections {
    target: root.Window.window
    function onActiveFocusItemChanged() {
      var item = root.Window.window.activeFocusItem
      if (!item || !root.isInside(item)) {
        return
      }
      var top = item.mapToItem(root.contentItem, 0, 0).y
      if (top < root.contentY) {
        root.contentY = Math.max(0, top - Theme.spacingLarge)
      } else if (top + item.height > root.contentY + root.height) {
        root.contentY = Math.min(root.contentHeight - root.height,
                                 top + item.height + Theme.spacingLarge - root.height)
      }
    }
  }
}
