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
  // "system", "light" or "dark"
  property string theme: backend.uiSetting("theme", "dark")

  // The title bar continues the toolbar below it
  readonly property var titleBarColors: [Hx.Theme.surfaceContainer, Hx.Theme.text]

  function colorTitleBar() {
    systemTheme.colorTitleBar(root, titleBarColors[0], titleBarColors[1])
  }

  function selectUnit(index) {
    unitIndex = index
    backend.setUiSetting("lengthUnit", unit.name)
  }

  function copyResults() {
    if (results.hasResult) {
      backend.copyToClipboard(results.summary())
      copiedTimer.restart()
      statusBar.show("Results copied", false)
    }
  }

  function exportResults() {
    if (results.hasResult) {
      var outcome = backend.exportResults(results.summary(), results.csv())
      if (outcome.message) {
        statusBar.show(outcome.message, outcome.error)
      }
    }
  }

  function selectTheme(name) {
    theme = name
    backend.setUiSetting("theme", name)
  }

  function loadSettings() {
    var name = backend.uiSetting("lengthUnit", "mm")
    unitIndex = Math.max(0, Format.lengthUnits.findIndex(function (unit) { return unit.name === name }))
    // The window may have been on a larger screen before
    width = Math.max(minimumWidth, Math.min(Number(backend.uiSetting("width", 1280)), Screen.desktopAvailableWidth))
    height = Math.max(minimumHeight, Math.min(Number(backend.uiSetting("height", 800)), Screen.desktopAvailableHeight))
    geometry.SplitView.preferredWidth = Number(backend.uiSetting("leftWidth", 304))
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

  width: 1280
  height: 800
  minimumWidth: 880
  minimumHeight: 520
  title: (backend.fileName ? backend.fileName + " – " : "") + "HexaMetric"
  color: Hx.Theme.background
  font.pixelSize: Hx.Theme.fontBody

  Component.onCompleted: {
    loadSettings()
    windowFrame.attach(root, toolBar, toolBar.windowButtons)
    colorTitleBar()
    visible = true
    console.log("Ready")
  }
  onTitleBarColorsChanged: colorTitleBar()
  onClosing: saveSettings()

  Binding {
    target: Hx.Theme
    property: "dark"
    value: root.theme === "system" ? systemTheme.dark : root.theme === "dark"
  }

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
    sequence: "Ctrl+E"
    onActivated: root.exportResults()
  }
  Shortcut {
    sequence: "Ctrl+M"
    onActivated: materialDialog.open()
  }
  Shortcut {
    sequence: "Ctrl+,"
    onActivated: settingsDialog.open()
  }
  Shortcut {
    sequence: "F1"
    onActivated: shortcutsDialog.open()
  }
  Shortcut {
    sequence: "Ctrl+Q"
    onActivated: root.close()
  }
  Shortcut {
    sequence: "Ctrl+G"
    onActivated: viewport.toggleGrid()
  }
  Shortcut {
    sequence: "Ctrl+0"
    onActivated: viewport.fit()
  }
  Instantiator {
    model: viewport.views

    Shortcut {
      sequence: "Ctrl+" + (index + 1)
      onActivated: viewport.showView(modelData)
    }
  }

  MaterialDialog { id: materialDialog }

  SettingsDialog {
    id: settingsDialog
    unitIndex: root.unitIndex
    theme: root.theme
    onUnitSelected: root.selectUnit(index)
    onThemeSelected: root.selectTheme(theme)
  }

  ShortcutsDialog { id: shortcutsDialog }

  AboutDialog { id: aboutDialog }

  header: AppToolBar {
    id: toolBar
    maximized: root.visibility === Window.Maximized
    unitIndex: root.unitIndex
    canCopy: results.hasResult
    copied: copiedTimer.running
    onNewRequested: backend.reset()
    onCopyRequested: root.copyResults()
    onExportRequested: root.exportResults()
    onSettingsRequested: settingsDialog.open()
    onShortcutsRequested: shortcutsDialog.open()
    onAboutRequested: aboutDialog.open()
    onQuitRequested: root.close()
    onUnitSelected: root.selectUnit(index)
  }

  // Sets the window apart from others with the same color
  Rectangle {
    parent: root.contentItem.parent
    anchors.fill: parent
    z: 1
    visible: windowFrame.frameless && root.visibility === Window.Windowed
    color: "transparent"
    border.width: 1
    border.color: Hx.Theme.outlineVariant
  }

  footer: StatusBar {
    id: statusBar
    hasResult: results.hasResult
  }

  SplitView {
    id: split

    // Wide enough for the view controls. The panels share the rest.
    readonly property int viewportMinimum: 310
    readonly property real panelSpace: width - viewportMinimum - 2

    anchors.fill: parent

    handle: Rectangle {
      implicitWidth: 1
      color: SplitHandle.pressed || SplitHandle.hovered ? Hx.Theme.primary : Hx.Theme.outlineVariant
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
      SplitView.maximumWidth: Math.max(260, Math.min(420, Math.floor(split.panelSpace * 0.49)))
      unit: root.unit
      onMaterialRequested: materialDialog.open()
    }

    Viewport {
      id: viewport
      SplitView.fillWidth: true
      SplitView.minimumWidth: split.viewportMinimum
      unit: root.unit
      onShapeRequested: geometry.selectShape()
    }

    ResultsPanel {
      id: results
      SplitView.minimumWidth: 288
      SplitView.maximumWidth: Math.max(288, Math.min(440, Math.floor(split.panelSpace * 0.51)))
      unit: root.unit
    }
  }

  DropArea {
    id: dropArea

    function isGeometry(url) {
      return /\.(stl|dxf)$/i.test(url)
    }

    anchors.fill: parent
    keys: ["text/uri-list"]
    onEntered: drag.accepted = drag.hasUrls && isGeometry(drag.urls[0])
    onDropped: backend.openFile(drop.urls[0])

    Rectangle {
      anchors.fill: parent
      visible: dropArea.containsDrag
      color: Hx.Theme.scrim
      border.width: 2
      border.color: Hx.Theme.primary

      Hx.FloatingSurface {
        anchors.centerIn: parent
        width: dropLabel.width + 2 * Hx.Theme.spacingSection
        height: 56

        Text {
          id: dropLabel
          anchors.centerIn: parent
          text: "Drop the file to import it"
          color: Hx.Theme.text
          font.pixelSize: Hx.Theme.fontTitle
          font.weight: Font.Medium
        }
      }
    }
  }
}
