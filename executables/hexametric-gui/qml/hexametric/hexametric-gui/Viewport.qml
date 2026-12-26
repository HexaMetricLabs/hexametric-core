import QtQuick 2.15
import HexaMetric 1.0
import HexaMetric.Style 1.0 as Hx
import "Format.js" as Format

/**
* 3D view of the geometry with its size, axes and view controls
*/
Rectangle {
  id: root

  // Entry of Format.lengthUnits
  property var unit

  readonly property bool ready: backend.geometryState === "ready"
  readonly property bool canDraw: GraphicsInfo.api !== GraphicsInfo.Software
  readonly property bool showsPart: ready && canDraw

  function showView(name) {
    part.showView(name)
  }

  function fit() {
    part.fit()
  }

  // Color of the part. Without a material it is neutral.
  function materialColor(family, grade) {
    if (family === "Gold" && grade) {
      return grade.indexOf("White") >= 0 ? "#D9D6CC" : grade.indexOf("Rose") >= 0 ? "#D9A07E" : "#DDB345"
    }
    var colors = {
      "Alloy copper": "#C27F55", "Copper": "#C8754A", "Brass": "#CDAE55", "Bronze": "#B08345",
      "Gold": "#DDB345", "Silver": "#D5D8DC", "Platinum": "#C9CCCE", "Palladium": "#BFC2C4",
      "Plastic": "#6F9FC8", "Aluminium": "#B9C1C9", "Titanium": "#9A9CA3"
    }
    return colors[family] || "#9DA8B3"
  }

  color: Hx.Theme.canvas
  clip: true

  PartItem {
    id: part
    anchors.fill: parent
    visible: root.showsPart
    mesh: backend.mesh
    color: root.materialColor(backend.material.family, backend.material.grade)
    onNavigated: hint.used = true
  }

  // A new part starts in the default view
  Connections {
    target: backend
    function onShapeChanged() { part.showView("perspective") }
    function onFileChanged() { part.showView("perspective") }
  }

  // Nothing to see
  Column {
    anchors.centerIn: parent
    width: Math.min(parent.width - 2 * Hx.Theme.spacingSection, 340)
    spacing: Hx.Theme.spacingLarge
    visible: !root.showsPart

    Hx.EmptyState {
      width: parent.width
      error: backend.geometryState === "invalid"
      iconName: error ? "error" : "cube"
      title: {
        switch (backend.geometryState) {
        case "ready":
          return "The 3D view needs OpenGL"
        case "invalid":
          return backend.fileError ? "This file can't be used" : "The dimensions aren't valid"
        case "incomplete":
          return backend.needsFile && !backend.fileName ? "No file selected" : "The geometry isn't complete"
        }
        return "No geometry to display"
      }
      text: root.ready ? "All calculations still work." : backend.geometryMessage
    }

    Hx.Button {
      anchors.horizontalCenter: parent.horizontalCenter
      visible: backend.geometryState === "empty" || backend.fileError !== ""
               || (backend.needsFile && backend.fileName === "")
      iconName: "open"
      text: backend.fileError ? "Choose another file…" : "Open file…"
      onClicked: backend.chooseFile()
    }
  }

  // View controls
  Row {
    id: controls
    anchors.top: parent.top
    anchors.topMargin: Hx.Theme.spacing
    anchors.horizontalCenter: parent.horizontalCenter
    spacing: 2
    visible: root.showsPart

    Repeater {
      model: [
        {name: "perspective", label: "Perspective"},
        {name: "front", label: "Front"},
        {name: "top", label: "Top"},
        {name: "side", label: "Side"}
      ]

      Hx.Button {
        quiet: true
        text: modelData.label
        checked: part.view === modelData.name
        toolTip: modelData.label + " view"
        shortcut: "Ctrl+" + (index + 1)
        Accessible.checkable: true
        Accessible.checked: checked
        onClicked: part.showView(modelData.name)
      }
    }

    Item { width: Hx.Theme.spacingSmall; height: 1 }

    Hx.Button {
      quiet: true
      iconName: "fit"
      toolTip: "Fit the part into the view"
      shortcut: "Ctrl+0"
      onClicked: part.fit()
    }
  }

  // Axes of the part
  Canvas {
    id: axes

    readonly property var directions: part.axes

    anchors.left: parent.left
    anchors.bottom: parent.bottom
    anchors.margins: Hx.Theme.spacing
    width: 72
    height: 72
    visible: root.showsPart
    onDirectionsChanged: requestPaint()
    Accessible.name: "Directions of the axes"

    onPaint: {
      var ctx = getContext("2d")
      ctx.reset()
      ctx.font = Hx.Theme.fontSmall + "px sans-serif"
      ctx.textAlign = "center"
      ctx.textBaseline = "middle"
      ctx.lineWidth = 1.5
      var lines = directions.map(function (direction, index) {
        return {to: direction, name: "XYZ"[index], color: ["#E0736B", "#7DBB6D", "#6BA3E0"][index]}
      })
      // Axes to the viewer are drawn last
      lines.sort(function (a, b) { return a.to.z - b.to.z })
      lines.forEach(function (line) {
        ctx.strokeStyle = line.color
        ctx.fillStyle = line.color
        ctx.beginPath()
        ctx.moveTo(36, 36)
        ctx.lineTo(36 + line.to.x * 22, 36 - line.to.y * 22)
        ctx.stroke()
        // An axis straight to the viewer or away from it is only a point
        if (Math.sqrt(line.to.x * line.to.x + line.to.y * line.to.y) > 0.2) {
          ctx.fillText(line.name, 36 + line.to.x * 30, 36 - line.to.y * 30)
        }
      })
    }
  }

  // Size and projection
  Column {
    anchors.right: parent.right
    anchors.bottom: parent.bottom
    anchors.margins: Hx.Theme.spacingLarge
    spacing: 2
    visible: root.ready

    Text {
      anchors.right: parent.right
      text: backend.size.map(function (side) {
        return Format.plain(Number((side / root.unit.meters).toPrecision(4)))
      }).join(" × ") + " " + root.unit.name
      color: Hx.Theme.text
      font.pixelSize: Hx.Theme.fontBody
      Accessible.name: "Size: " + text
    }

    Text {
      anchors.right: parent.right
      visible: root.showsPart
      text: "X × Y × Z · " + (part.perspective ? "Perspective" : "Orthographic")
      color: Hx.Theme.textMuted
      font.pixelSize: Hx.Theme.fontSmall
    }
  }

  // Only until the user knows it
  Text {
    id: hint

    property bool used: false

    anchors.top: controls.bottom
    anchors.topMargin: Hx.Theme.spacing
    anchors.horizontalCenter: parent.horizontalCenter
    visible: root.showsPart && !used
    text: "Drag to rotate, scroll to zoom, right-drag to move"
    color: Hx.Theme.textMuted
    font.pixelSize: Hx.Theme.fontSmall
  }
}
