import QtQuick 2.15
import HexaMetric.Style 1.0 as Hx

/**
* One of the inputs that a result needs, and if it is there
*/
Row {
  id: root

  property string text
  property bool done: false
  property bool error: false
  // The next one to do
  property bool current: false

  spacing: Hx.Theme.spacing
  Accessible.role: Accessible.StaticText
  Accessible.name: text + (done ? ", done" : error ? ", invalid" : "")

  Hx.Icon {
    name: root.error ? "error" : root.done ? "check-circle" : "circle"
    color: root.error ? Hx.Theme.error
                      : root.done ? Hx.Theme.success : root.current ? Hx.Theme.primary : Hx.Theme.textDisabled
  }

  Text {
    anchors.verticalCenter: parent.verticalCenter
    width: root.width - Hx.Theme.iconSize - root.spacing
    text: root.text
    color: root.error ? Hx.Theme.error : root.current ? Hx.Theme.text : Hx.Theme.textSecondary
    font.pixelSize: Hx.Theme.fontBody
    font.weight: root.current ? Font.Medium : Font.Normal
    elide: Text.ElideRight
  }
}
