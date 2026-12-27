import QtQuick 2.15
import HexaMetric.Style 1.0 as Hx
import "Format.js" as Format

/**
* Actions for the whole calculation and the length unit. The title bar above has
* the names of the application and the file
*/
Rectangle {
  id: root

  property int unitIndex
  property bool canCopy
  property bool copied

  signal newRequested()
  signal importRequested()
  signal copyRequested()
  signal exportRequested()
  signal settingsRequested()
  signal shortcutsRequested()
  signal aboutRequested()
  signal quitRequested()
  signal unitSelected(int index)

  height: 40
  color: Hx.Theme.surfaceContainer

  Row {
    anchors.left: parent.left
    // The icon of the first button lines up with the panel below
    anchors.leftMargin: Hx.Theme.spacingSmall
    anchors.verticalCenter: parent.verticalCenter
    spacing: Hx.Theme.spacingSmall

    Hx.Button {
      iconName: "new"
      text: "New"
      toolTip: "Clear everything and start a new calculation"
      shortcut: "Ctrl+N"
      enabled: !backend.empty
      onClicked: root.newRequested()
    }

    Hx.Button {
      iconName: "import"
      text: "Import"
      toolTip: "Import an STL model or a DXF drawing"
      shortcut: "Ctrl+O"
      onClicked: root.importRequested()
    }

    // Between the input and the results
    Rectangle {
      anchors.verticalCenter: parent.verticalCenter
      width: 1
      height: 20
      color: Hx.Theme.outlineVariant
    }

    Hx.Button {
      iconName: root.copied ? "check" : "copy"
      text: "Copy"
      toolTip: root.copied ? "Copied" : "Copy the results"
      shortcut: "Ctrl+Shift+C"
      enabled: root.canCopy
      onClicked: root.copyRequested()
    }

    Hx.Button {
      iconName: "export"
      text: "Export"
      toolTip: "Export the results"
      shortcut: "Ctrl+E"
      enabled: root.canCopy
      onClicked: root.exportRequested()
    }
  }

  Row {
    anchors.right: parent.right
    anchors.rightMargin: Hx.Theme.spacing
    anchors.verticalCenter: parent.verticalCenter
    spacing: Hx.Theme.spacingSmall

    Text {
      anchors.verticalCenter: parent.verticalCenter
      width: Math.ceil(implicitWidth)
      rightPadding: Hx.Theme.spacingSmall
      text: "Units"
      color: Hx.Theme.textSecondary
      font.pixelSize: Hx.Theme.fontBody
    }

    Hx.ComboBox {
      width: 72
      model: Format.lengthUnits.map(function (unit) { return unit.name })
      selectedIndex: root.unitIndex
      Accessible.name: "Length unit"
      onActivated: root.unitSelected(index)
    }

    Item { width: Hx.Theme.spacingSmall; height: 1 }

    Hx.Button {
      iconName: "settings"
      toolTip: "Settings"
      shortcut: "Ctrl+,"
      onClicked: root.settingsRequested()
    }

    Hx.Button {
      iconName: "more"
      toolTip: "More"
      down: pressed || moreMenu.visible
      onClicked: moreMenu.open()

      Hx.Menu {
        id: moreMenu
        x: parent.width - width

        Hx.MenuItem {
          text: "Keyboard shortcuts"
          shortcut: "F1"
          onTriggered: root.shortcutsRequested()
        }

        Hx.MenuItem {
          text: "About HexaMetric"
          onTriggered: root.aboutRequested()
        }

        Hx.MenuSeparator {}

        Hx.MenuItem {
          text: "Quit"
          shortcut: "Ctrl+Q"
          onTriggered: root.quitRequested()
        }
      }
    }
  }
}
