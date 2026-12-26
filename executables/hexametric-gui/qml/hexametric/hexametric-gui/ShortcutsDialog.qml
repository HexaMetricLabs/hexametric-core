import QtQuick 2.15
import HexaMetric.Style 1.0 as Hx

/**
* All keyboard shortcuts and mouse gestures
*/
Hx.Dialog {
  id: root

  title: "Keyboard shortcuts"
  implicitWidth: 420

  contentItem: Column {
    spacing: Hx.Theme.spacing

    Repeater {
      model: [
        ["New calculation", "Ctrl+N"], ["Import a file", "Ctrl+O"], ["Select a material", "Ctrl+M"],
        ["Copy the results", "Ctrl+Shift+C"], ["Export the results", "Ctrl+E"], ["Settings", "Ctrl+,"],
        ["Fit the part into the view", "Ctrl+0"], ["Isometric, front, top, right", "Ctrl+1 … 4"],
        ["Back, left, bottom", "Ctrl+5 … 7"], ["Show or hide the grid", "Ctrl+G"],
        ["Rotate the part", "Drag"], ["Move the part", "Right-drag"], ["Zoom", "Scroll"]
      ]

      Item {
        width: parent.width
        height: 20

        Text {
          anchors.verticalCenter: parent.verticalCenter
          text: modelData[0]
          color: Hx.Theme.text
          font.pixelSize: Hx.Theme.fontBody
        }

        Text {
          anchors.right: parent.right
          anchors.verticalCenter: parent.verticalCenter
          text: modelData[1]
          color: Hx.Theme.textSecondary
          font.pixelSize: Hx.Theme.fontBody
        }
      }
    }
  }
}
