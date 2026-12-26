import QtQuick 2.15
import QtQuick.Window 2.15
import QtQuick.Controls 2.15
import HexaMetric.Style 1.0 as Hx
import "Format.js" as Format

/**
* Main window: configuration on the left, geometry in the middle and results on
* the right
*/
ApplicationWindow {
  id: root

  property int unitIndex: 0
  readonly property var unit: Format.lengthUnits[unitIndex]

  function selectUnit(index) {
    unitIndex = index
    backend.setUiSetting("lengthUnit", unit.name)
  }

  function copyResults() {
    if (results.hasResult) {
      backend.copyToClipboard(results.summary())
      copiedTimer.restart()
    }
  }

  function loadSettings() {
    var name = backend.uiSetting("lengthUnit", "mm")
    unitIndex = Math.max(0, Format.lengthUnits.findIndex(function (unit) { return unit.name === name }))
    // The window may have been on a larger screen before
    width = Math.max(minimumWidth, Math.min(Number(backend.uiSetting("width", 1200)), Screen.desktopAvailableWidth))
    height = Math.max(minimumHeight, Math.min(Number(backend.uiSetting("height", 760)), Screen.desktopAvailableHeight))
    geometry.SplitView.preferredWidth = Number(backend.uiSetting("leftWidth", 300))
    results.SplitView.preferredWidth = Number(backend.uiSetting("rightWidth", 320))
  }

  function saveSettings() {
    if (visibility === Window.Windowed) {
      backend.setUiSetting("width", width)
      backend.setUiSetting("height", height)
    }
    backend.setUiSetting("leftWidth", geometry.width)
    backend.setUiSetting("rightWidth", results.width)
  }

  width: 1200
  height: 760
  minimumWidth: 920
  minimumHeight: 540
  title: (backend.fileName ? backend.fileName + " – " : "") + "HexaMetric"
  color: Hx.Theme.canvas
  font.pixelSize: Hx.Theme.fontBody

  Component.onCompleted: {
    loadSettings()
    console.log("Ready")
  }
  onClosing: saveSettings()

  Timer {
    id: copiedTimer
    interval: 1500
  }

  // Results that changed are not the copied ones anymore
  Connections {
    target: backend
    function onResultChanged() { copiedTimer.stop() }
  }

  Shortcut {
    sequence: "Ctrl+N"
    onActivated: backend.reset()
  }
  Shortcut {
    sequence: "Ctrl+O"
    onActivated: backend.chooseFile()
  }
  Shortcut {
    sequence: "Ctrl+Shift+C"
    onActivated: root.copyResults()
  }
  Shortcut {
    sequence: "Ctrl+0"
    onActivated: viewport.fit()
  }
  Shortcut {
    sequence: "Ctrl+1"
    onActivated: viewport.showView("perspective")
  }
  Shortcut {
    sequence: "Ctrl+2"
    onActivated: viewport.showView("front")
  }
  Shortcut {
    sequence: "Ctrl+3"
    onActivated: viewport.showView("top")
  }
  Shortcut {
    sequence: "Ctrl+4"
    onActivated: viewport.showView("side")
  }

  header: AppToolBar {
    unitIndex: root.unitIndex
    canCopy: results.hasResult
    copied: copiedTimer.running
    onNewRequested: backend.reset()
    onOpenRequested: backend.chooseFile()
    onCopyRequested: root.copyResults()
    onUnitSelected: root.selectUnit(index)
  }

  SplitView {
    id: split

    // Wide enough for the view controls. The panels share the rest.
    readonly property int viewportMinimum: 290
    readonly property real panelSpace: width - viewportMinimum - 2

    anchors.fill: parent

    handle: Rectangle {
      implicitWidth: 1
      color: SplitHandle.pressed || SplitHandle.hovered ? Hx.Theme.accent : Hx.Theme.separator
      // Easier to grab than the thin line
      containmentMask: Item {
        x: -4
        width: 9
        height: root.height
      }
    }

    GeometryPanel {
      id: geometry
      SplitView.minimumWidth: 260
      SplitView.maximumWidth: Math.max(260, Math.min(420, split.panelSpace * 0.47))
      unit: root.unit
    }

    Viewport {
      id: viewport
      SplitView.fillWidth: true
      SplitView.minimumWidth: split.viewportMinimum
      unit: root.unit
    }

    ResultsPanel {
      id: results
      SplitView.minimumWidth: 290
      SplitView.maximumWidth: Math.max(290, Math.min(440, split.panelSpace * 0.53))
      unit: root.unit
    }
  }
}
