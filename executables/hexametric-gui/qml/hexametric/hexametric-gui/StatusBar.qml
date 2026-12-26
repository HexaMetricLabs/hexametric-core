import QtQuick 2.15
import HexaMetric.Style 1.0 as Hx
import "Format.js" as Format

/**
* State of the calculation on the left, facts about the geometry on the right
*/
Rectangle {
  id: root

  property bool hasResult: false

  readonly property string condition: message.running ? message.error ? "error" : "done"
    : backend.geometryState === "loading" ? "loading"
      : backend.geometryState === "invalid" ? "error" : hasResult ? "done" : "waiting"

  /** Show the outcome of an action for a few seconds */
  function show(text, error) {
    message.text = text
    message.error = error
    message.restart()
  }

  height: 28
  color: Hx.Theme.surfaceContainer
  Accessible.role: Accessible.StatusBar
  Accessible.name: stateLabel.text

  Timer {
    id: message
    property string text
    property bool error: false
    interval: 4000
  }

  Row {
    anchors.left: parent.left
    anchors.leftMargin: Hx.Theme.spacingLarge
    anchors.right: details.left
    anchors.rightMargin: Hx.Theme.spacingLarge
    anchors.verticalCenter: parent.verticalCenter
    spacing: 6

    Hx.Icon {
      id: stateIcon
      anchors.verticalCenter: parent.verticalCenter
      width: 16
      name: ({error: "error", done: "check-circle", loading: "hourglass", waiting: "circle"})[root.condition]
      color: ({error: Hx.Theme.error, done: Hx.Theme.success, loading: Hx.Theme.primary,
               waiting: Hx.Theme.textMuted})[root.condition]
    }

    Text {
      id: stateLabel
      width: parent.width - stateIcon.width - parent.spacing
      anchors.verticalCenter: parent.verticalCenter
      text: message.running ? message.text
                            : root.hasResult ? "Calculated"
                                             : (backend.geometryState === "ready" ? "Geometry is valid. " : "") + backend.nextStep
      color: root.condition === "error" ? Hx.Theme.error : Hx.Theme.textSecondary
      font.pixelSize: Hx.Theme.fontSmall
      elide: Text.ElideRight
    }
  }

  Text {
    id: details
    anchors.right: parent.right
    anchors.rightMargin: Hx.Theme.spacingLarge
    anchors.verticalCenter: parent.verticalCenter
    text: backend.fileInfo.format === undefined
          ? "" : [backend.fileInfo.format, Format.fileSize(backend.fileInfo.bytes),
                  Format.fileContent(backend.fileInfo), "File unit " + Format.unitName(backend.fileUnit)].join(" · ")
    color: Hx.Theme.textSecondary
    font.pixelSize: Hx.Theme.fontSmall
  }
}
