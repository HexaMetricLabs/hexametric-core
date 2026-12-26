import QtQuick 2.15
import HexaMetric 1.0
import HexaMetric.Style 1.0 as Hx
import "Format.js" as Format
import "MaterialLook.js" as MaterialLook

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
  readonly property var look: MaterialLook.look(backend.material.family, backend.material.grade)
  // With their shortcuts Ctrl+1 to Ctrl+7
  readonly property var views: ["isometric", "front", "top", "right", "back", "left", "bottom"]

  signal shapeRequested()

  function showView(name) {
    part.showView(name)
  }

  function fit() {
    part.fit()
  }

  function toggleGrid() {
    part.grid = !part.grid
    backend.setUiSetting("grid", part.grid)
  }

  function title(name) {
    return name.charAt(0).toUpperCase() + name.slice(1)
  }

  color: Hx.Theme.background
  clip: true

  PartItem {
    id: part
    anchors.fill: parent
    visible: root.showsPart
    mesh: backend.mesh
    color: root.look.color
    metalness: root.look.metalness
    roughness: root.look.roughness
    wireColor: Hx.Theme.textSecondary
    gridColor: Hx.Theme.grid
    gridUnit: root.unit.meters
    duration: Hx.Theme.durationMedium
    onNavigated: hint.used = true
    Component.onCompleted: {
      perspective = String(backend.uiSetting("perspective", true)) === "true"
      grid = String(backend.uiSetting("grid", true)) === "true"
      renderMode = Number(backend.uiSetting("renderMode", PartItem.ShadedWithEdges))
    }
  }

  // A new part starts in the default view
  Connections {
    target: backend
    function onShapeChanged() { part.showView("isometric", false) }
    function onFileChanged() { part.showView("isometric", false) }
  }

  // Nothing to see
  Column {
    anchors.centerIn: parent
    width: Math.min(parent.width - 2 * Hx.Theme.spacingSection, 360)
    spacing: Hx.Theme.spacingLarge
    visible: !root.showsPart && (backend.geometryState !== "loading" || !loadingDelay.running)

    // Small files are loaded before the user could read a message
    Timer {
      id: loadingDelay
      interval: 200
      running: backend.geometryState === "loading"
    }

    Hx.EmptyState {
      width: parent.width
      error: backend.geometryState === "invalid"
      iconName: error ? "error" : backend.geometryState === "loading" ? "hourglass" : "cube"
      title: {
        switch (backend.geometryState) {
        case "ready":
          return "The 3D view needs OpenGL"
        case "loading":
          return "Loading"
        case "invalid":
          return backend.fileError ? "This file can't be used" : "The dimensions aren't valid"
        case "incomplete":
          return backend.needsFile && !backend.fileName ? "No file selected" : "Enter dimensions"
        }
        return "Start with a geometry"
      }
      text: root.ready ? "All calculations still work."
                       : backend.geometryState === "empty"
                         ? "Select a shape, an STL model or a DXF drawing from the list. You can also drop a file here."
                         : backend.geometryMessage
    }

    Row {
      anchors.horizontalCenter: parent.horizontalCenter
      spacing: Hx.Theme.spacing

      Hx.Button {
        visible: backend.geometryState === "empty"
        variant: "filled"
        iconName: "cube"
        text: "Select geometry"
        onClicked: root.shapeRequested()
      }

      Hx.Button {
        visible: backend.fileError !== "" || (backend.needsFile && backend.fileName === "")
        variant: "outlined"
        iconName: "import"
        text: backend.fileError ? "Choose another file…" : "Import file…"
        onClicked: backend.chooseFile()
      }
    }
  }

  // View controls
  Hx.FloatingSurface {
    id: controls
    anchors.top: parent.top
    anchors.topMargin: Hx.Theme.spacingMedium
    x: Math.round((parent.width - width) / 2)
    width: controlRow.width + 8
    height: controlRow.height + 8
    visible: root.showsPart

    Row {
      id: controlRow
      anchors.centerIn: parent
      spacing: 2

      Hx.Button {
        implicitHeight: Hx.Theme.controlHeightSmall
        leftPadding: 5
        rightPadding: 1
        iconName: "cube"
        hasMenu: true
        toolTip: "Standard views"
        down: pressed || viewMenu.visible
        onClicked: viewMenu.open()

        Hx.Menu {
          id: viewMenu
          implicitWidth: 180

          Repeater {
            model: root.views

            Hx.MenuItem {
              text: root.title(modelData)
              shortcut: "Ctrl+" + (index + 1)
              onTriggered: part.showView(modelData)
            }
          }
        }
      }

      Hx.Button {
        implicitHeight: Hx.Theme.controlHeightSmall
        leftPadding: 5
        iconName: part.perspective ? "perspective" : "orthographic"
        toolTip: part.perspective ? "Perspective. Click for orthographic" : "Orthographic. Click for perspective"
        onClicked: {
          part.perspective = !part.perspective
          backend.setUiSetting("perspective", part.perspective)
        }
      }

      Hx.Button {
        implicitHeight: Hx.Theme.controlHeightSmall
        leftPadding: 5
        iconName: "fit"
        toolTip: "Fit the part into the view"
        shortcut: "Ctrl+0"
        onClicked: part.fit()
      }

      Hx.Button {
        implicitHeight: Hx.Theme.controlHeightSmall
        leftPadding: 5
        iconName: "home"
        toolTip: "Reset the camera"
        shortcut: "Ctrl+1"
        onClicked: part.showView("isometric")
      }

      Separator {}

      Hx.Button {
        implicitHeight: Hx.Theme.controlHeightSmall
        leftPadding: 5
        iconName: "grid"
        checked: part.grid
        toolTip: part.grid ? "Hide the grid" : "Show the grid"
        shortcut: "Ctrl+G"
        Accessible.checkable: true
        Accessible.checked: checked
        onClicked: root.toggleGrid()
      }

      Separator {}

      Hx.SegmentedControl {
        name: "Rendering"
        buttonHeight: Hx.Theme.controlHeightSmall
        // In the order of PartItem.RenderMode
        options: [
          {icon: "shaded", toolTip: "Shaded"},
          {icon: "shaded-edges", toolTip: "Shaded with edges"},
          {icon: "wireframe", toolTip: "Wireframe"}
        ]
        selectedIndex: part.renderMode
        onActivated: {
          part.renderMode = index
          backend.setUiSetting("renderMode", index)
        }
      }
    }
  }

  component Separator: Item {
    width: 9
    height: Hx.Theme.controlHeightSmall

    Rectangle {
      anchors.centerIn: parent
      width: 1
      height: 16
      color: Hx.Theme.outlineVariant
    }
  }

  // Only until the user knows it
  Text {
    id: hint

    property bool used: false

    anchors.top: controls.bottom
    anchors.topMargin: Hx.Theme.spacing
    anchors.horizontalCenter: parent.horizontalCenter
    // A small view has no space for it
    visible: root.showsPart && !used && parent.width > 400
    text: "Drag to rotate, scroll to zoom, right-drag to move"
    color: Hx.Theme.textMuted
    font.pixelSize: Hx.Theme.fontSmall
  }

  // Axes of the part
  Canvas {
    id: axes

    readonly property var directions: part.axes
    readonly property var colors: Hx.Theme.axes

    anchors.left: parent.left
    anchors.bottom: parent.bottom
    anchors.margins: Hx.Theme.spacing
    width: 72
    height: 72
    visible: root.showsPart
    onDirectionsChanged: requestPaint()
    onColorsChanged: requestPaint()
    Accessible.name: "Directions of the axes"

    onPaint: {
      var ctx = getContext("2d")
      ctx.reset()
      ctx.font = Hx.Theme.fontSmall + "px Roboto"
      ctx.textAlign = "center"
      ctx.textBaseline = "middle"
      ctx.lineWidth = 1.5
      var lines = directions.map(function (direction, index) {
        return {to: direction, name: "XYZ"[index], color: colors[index]}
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

  // Keeps the size readable on top of the grid
  Rectangle {
    anchors.fill: size
    anchors.margins: -Hx.Theme.spacingSmall
    visible: size.visible
    radius: Hx.Theme.radiusSmall
    color: Hx.Theme.background
    opacity: 0.8
  }

  // Size and scale
  Column {
    id: size
    anchors.right: parent.right
    anchors.bottom: parent.bottom
    anchors.margins: Hx.Theme.spacingMedium
    spacing: 2
    visible: root.ready

    Text {
      anchors.right: parent.right
      text: backend.size.map(function (side) {
        return Format.plain(Number((side / root.unit.meters).toPrecision(4)))
      }).join(" × ") + " " + root.unit.name
      color: Hx.Theme.text
      font.pixelSize: Hx.Theme.fontBody
      font.weight: Font.Medium
      Accessible.name: "Size: " + text
    }

    Text {
      anchors.right: parent.right
      text: "X × Y × Z" + (root.showsPart && part.grid
                           ? " · Grid " + Format.plain(part.gridStep / root.unit.meters) + " " + root.unit.name : "")
      color: Hx.Theme.textMuted
      font.pixelSize: Hx.Theme.fontSmall
    }
  }
}
