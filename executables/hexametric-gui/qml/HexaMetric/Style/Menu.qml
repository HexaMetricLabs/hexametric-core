import QtQuick 2.15
import QtQuick.Window 2.15
import QtQuick.Templates 2.15 as T

/**
* List of actions that opens below a button
*/
T.Menu {
  id: root

  implicitWidth: 240
  implicitHeight: Math.min(contentItem.implicitHeight + 2 * padding, Window.window ? Window.window.height - 2 * margins : 600)
  y: parent ? parent.height + 4 : 0
  margins: 8
  padding: 4

  enter: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.durationShort } }

  contentItem: ListView {
    implicitHeight: contentHeight
    model: root.contentModel
    currentIndex: root.currentIndex
    interactive: contentHeight > height
    boundsBehavior: Flickable.StopAtBounds
    clip: true
  }

  background: FloatingSurface {}
}
