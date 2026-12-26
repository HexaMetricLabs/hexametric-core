import QtQuick 2.15
import QtQuick.Controls 2.15
import HexaMetric 1.0

/**
* 3D view of the part with buttons to look at it from the main sides
*/
Item {
  id: root

  property alias mesh: part.mesh
  property alias color: part.color
  property bool valid
  // Shown if there is no part
  property string message
  property string sizeText

  readonly property bool canDraw: GraphicsInfo.api !== GraphicsInfo.Software

  function resetView() {
    part.resetView()
  }

  PartItem {
    id: part
    anchors.fill: parent
    visible: root.valid && root.canDraw
  }

  Label {
    anchors.centerIn: parent
    visible: !root.valid || !root.canDraw
    text: root.valid ? "The 3D view needs OpenGL" : root.message
    color: "#A9B4C0"
  }

  Label {
    anchors.horizontalCenter: parent.horizontalCenter
    anchors.top: parent.top
    anchors.topMargin: 8
    visible: root.valid
    text: root.sizeText
    color: "#A9B4C0"
  }

  Column {
    anchors.horizontalCenter: parent.horizontalCenter
    anchors.bottom: parent.bottom
    spacing: 8
    visible: part.visible

    Label {
      anchors.horizontalCenter: parent.horizontalCenter
      text: "Drag to rotate, scroll to zoom, right-drag to move"
      color: "#A9B4C0"
      font.pixelSize: 12
    }

    Row {
      anchors.horizontalCenter: parent.horizontalCenter
      spacing: 6

      Repeater {
        model: [
          {name: "3D", down: 25, right: -35},
          {name: "Front", down: 0, right: 0},
          {name: "Top", down: 90, right: 0},
          {name: "Side", down: 0, right: -90}
        ]

        Button {
          width: 64
          height: 28
          text: modelData.name
          onClicked: part.showFrom(modelData.down, modelData.right)
        }
      }
    }
  }
}
