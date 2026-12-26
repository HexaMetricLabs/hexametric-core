import QtQuick 2.15
import HexaMetric.Style 1.0 as Hx
import "Format.js" as Format

/**
* Actions for the whole calculation and the length unit
*/
Rectangle {
  id: root

  property int unitIndex
  property bool canCopy
  property bool copied

  signal newRequested()
  signal copyRequested()
  signal exportRequested()
  signal settingsRequested()
  signal shortcutsRequested()
  signal aboutRequested()
  signal quitRequested()
  signal unitSelected(int index)

  height: 48
  color: Hx.Theme.surfaceContainer

  Row {
    id: left
    anchors.left: parent.left
    anchors.leftMargin: Hx.Theme.spacingLarge
    anchors.verticalCenter: parent.verticalCenter
    spacing: Hx.Theme.spacingSmall

    Hx.Logo {
      anchors.verticalCenter: parent.verticalCenter
      width: 22
    }

    Text {
      anchors.verticalCenter: parent.verticalCenter
      width: Math.ceil(implicitWidth)
      leftPadding: Hx.Theme.spacingSmall
      rightPadding: Hx.Theme.spacingLarge
      text: "HexaMetric"
      color: Hx.Theme.text
      font.pixelSize: Hx.Theme.fontBrand
      font.weight: Font.Medium
    }

    Hx.Button {
      iconName: "new"
      text: "New"
      toolTip: "Clear everything and start a new calculation"
      shortcut: "Ctrl+N"
      enabled: !backend.empty
      onClicked: root.newRequested()
    }
  }

  // Name of the file, in the middle of the window if there is enough space
  Text {
    readonly property real space: right.x - left.x - left.width - 2 * Hx.Theme.spacingSection

    x: Math.min(Math.max((parent.width - width) / 2, left.x + left.width + Hx.Theme.spacingSection),
                right.x - Hx.Theme.spacingSection - width)
    anchors.verticalCenter: parent.verticalCenter
    width: Math.min(implicitWidth, space)
    visible: space > 60
    text: backend.fileName
    color: Hx.Theme.textSecondary
    font.pixelSize: Hx.Theme.fontBody
    elide: Text.ElideMiddle
  }

  Row {
    id: right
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
      iconName: root.copied ? "check" : "copy"
      toolTip: root.copied ? "Copied" : "Copy the results"
      shortcut: "Ctrl+Shift+C"
      enabled: root.canCopy
      onClicked: root.copyRequested()
    }

    Hx.Button {
      iconName: "export"
      toolTip: "Export the results"
      shortcut: "Ctrl+E"
      enabled: root.canCopy
      onClicked: root.exportRequested()
    }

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
