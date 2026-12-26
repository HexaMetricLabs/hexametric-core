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
  signal openRequested()
  signal copyRequested()
  signal unitSelected(int index)

  height: 44
  color: Hx.Theme.surface

  Row {
    anchors.left: parent.left
    anchors.leftMargin: Hx.Theme.spacingLarge
    anchors.verticalCenter: parent.verticalCenter
    spacing: Hx.Theme.spacingSmall

    Hx.Logo { anchors.verticalCenter: parent.verticalCenter }

    Text {
      anchors.verticalCenter: parent.verticalCenter
      rightPadding: Hx.Theme.spacingLarge
      leftPadding: Hx.Theme.spacingSmall
      text: "HexaMetric"
      color: Hx.Theme.text
      font.pixelSize: Hx.Theme.fontTitle
      font.weight: Font.DemiBold
    }

    Hx.Button {
      quiet: true
      iconName: "add-file"
      text: "New"
      toolTip: "Clear everything and start a new calculation"
      shortcut: "Ctrl+N"
      enabled: !backend.empty
      onClicked: root.newRequested()
    }

    Hx.Button {
      quiet: true
      iconName: "open"
      text: "Open…"
      toolTip: "Open an STL model or a DXF drawing"
      shortcut: "Ctrl+O"
      onClicked: root.openRequested()
    }
  }

  Row {
    anchors.right: parent.right
    anchors.rightMargin: Hx.Theme.spacingLarge
    anchors.verticalCenter: parent.verticalCenter
    spacing: Hx.Theme.spacing

    Text {
      anchors.verticalCenter: parent.verticalCenter
      text: "Units"
      color: Hx.Theme.textSecondary
      font.pixelSize: Hx.Theme.fontBody
    }

    Hx.ComboBox {
      width: 68
      model: Format.lengthUnits.map(function (unit) { return unit.name })
      selectedIndex: root.unitIndex
      Accessible.name: "Length unit"
      onActivated: root.unitSelected(index)
    }

    Hx.Button {
      width: 124
      iconName: root.copied ? "check" : "copy"
      text: root.copied ? "Copied" : "Copy results"
      toolTip: "Copy the configuration and the results as text"
      shortcut: "Ctrl+Shift+C"
      enabled: root.canCopy
      onClicked: root.copyRequested()
    }
  }

  Rectangle {
    anchors.bottom: parent.bottom
    width: parent.width
    height: 1
    color: Hx.Theme.separator
  }
}
