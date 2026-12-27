import QtQuick 2.15
import HexaMetric.Style 1.0 as Hx
import "Format.js" as Format

/**
* Actions for the whole calculation and the length unit. It is also the
* title bar of the window.
*/
Rectangle {
  id: root

  property int unitIndex
  property bool canCopy
  property bool copied
  property bool maximized
  readonly property Item windowButtons: buttons

  signal newRequested()
  signal copyRequested()
  signal exportRequested()
  signal settingsRequested()
  signal shortcutsRequested()
  signal aboutRequested()
  signal quitRequested()
  signal unitSelected(int index)

  height: 40
  color: Hx.Theme.surfaceContainer

  Connections {
    target: windowFrame
    function onCaptionPressed() {
      units.popup.close()
      moreMenu.close()
    }
  }

  Hx.Logo {
    id: logo
    anchors.left: parent.left
    anchors.leftMargin: Hx.Theme.spacingLarge
    anchors.verticalCenter: parent.verticalCenter
  }

  Text {
    id: brand
    anchors.left: logo.right
    anchors.leftMargin: Hx.Theme.spacing
    anchors.verticalCenter: parent.verticalCenter
    width: Math.ceil(implicitWidth)
    text: "HexaMetric"
    color: Hx.Theme.text
    font.pixelSize: Hx.Theme.fontBrand
    font.weight: Font.Medium
  }

  Row {
    id: left
    anchors.left: brand.right
    anchors.leftMargin: Hx.Theme.spacingMedium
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

    // Between the input and the results
    Rectangle {
      anchors.verticalCenter: parent.verticalCenter
      width: 1
      height: 20
      color: Hx.Theme.outlineVariant
    }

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

  WindowButtons {
    id: buttons
    anchors.right: parent.right
    height: parent.height
    visible: windowFrame.custom
    maximized: root.maximized
  }

  Row {
    id: right
    anchors.right: buttons.visible ? buttons.left : parent.right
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
      id: units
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
