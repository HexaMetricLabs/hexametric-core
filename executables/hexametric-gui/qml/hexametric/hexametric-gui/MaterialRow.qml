import QtQuick 2.15
import QtQuick.Templates 2.15 as T
import HexaMetric.Style 1.0 as Hx

/**
* Material family or grade in the material dialog
*/
T.ItemDelegate {
  id: root

  property string title
  property string detail
  property string value
  property alias swatch: swatchItem.color
  property bool selected: false
  // The keyboard would pick this one
  property bool focused: false

  readonly property color foreground: selected ? Hx.Theme.textOnPrimaryContainer : Hx.Theme.text

  height: Hx.Theme.rowHeight
  hoverEnabled: true
  focusPolicy: Qt.NoFocus
  Accessible.name: [title, detail, value].filter(Boolean).join(", ")
  Accessible.selected: selected

  background: Rectangle {
    radius: Hx.Theme.radiusSmall
    color: root.selected ? Hx.Theme.primaryContainer : "transparent"
    border.width: root.focused ? 1 : 0
    border.color: Hx.Theme.primary

    Hx.StateLayer {
      control: root
      radius: parent.radius
    }
  }

  contentItem: Item {
    Hx.Swatch {
      id: swatchItem
      x: Hx.Theme.controlPadding
      anchors.verticalCenter: parent.verticalCenter
      visible: color.a > 0
    }

    Text {
      id: titleLabel
      anchors.left: swatchItem.visible ? swatchItem.right : parent.left
      anchors.leftMargin: Hx.Theme.controlPadding
      anchors.verticalCenter: parent.verticalCenter
      width: Math.min(implicitWidth, valueLabel.x - x - Hx.Theme.spacing)
      text: root.title
      color: root.foreground
      font.pixelSize: Hx.Theme.fontBody
      elide: Text.ElideRight
    }

    Text {
      anchors.left: titleLabel.right
      anchors.leftMargin: Hx.Theme.controlPadding
      anchors.right: valueLabel.left
      anchors.rightMargin: Hx.Theme.controlPadding
      anchors.baseline: titleLabel.baseline
      text: root.detail
      color: root.selected ? root.foreground : Hx.Theme.textMuted
      font.pixelSize: Hx.Theme.fontSmall
      elide: Text.ElideRight
    }

    Text {
      id: valueLabel
      anchors.right: parent.right
      anchors.rightMargin: Hx.Theme.controlPadding
      anchors.baseline: titleLabel.baseline
      text: root.value
      color: root.selected ? root.foreground : Hx.Theme.textSecondary
      font.pixelSize: Hx.Theme.fontBody
    }
  }
}
