import QtQuick 2.15
import QtQuick.Controls 2.15

/**
* Input for one length. The value is in meters, the text in the selected unit.
*/
Item {
  id: root

  property alias label: nameLabel.text
  property string unit
  property real metersPerUnit: 1
  property real meters
  readonly property bool valid: isFinite(meters) && meters > 0

  signal edited(real meters)

  function showValue() {
    if (valid) {
      // Rounding hides binary noise such as 3.9370078740157477
      field.text = String(Number((meters / metersPerUnit).toPrecision(8)))
    }
  }

  width: parent.width
  height: field.height + (valid ? 0 : errorLabel.height + 4)

  onMetersPerUnitChanged: showValue()
  Component.onCompleted: showValue()

  Label {
    id: nameLabel
    anchors.verticalCenter: field.verticalCenter
  }

  TextField {
    id: field
    anchors.right: unitLabel.left
    anchors.rightMargin: 8
    width: 130
    height: 32
    verticalAlignment: TextInput.AlignVCenter
    horizontalAlignment: TextInput.AlignRight
    selectByMouse: true
    Accessible.name: root.label

    onTextEdited: {
      var number = text.trim() === "" ? NaN : Number(text)
      root.edited(number * root.metersPerUnit)
    }
  }

  Label {
    id: unitLabel
    anchors.right: parent.right
    anchors.verticalCenter: field.verticalCenter
    width: 30
    text: root.unit
    color: "#A9B4C0"
  }

  Label {
    id: errorLabel
    anchors.top: field.bottom
    anchors.topMargin: 4
    anchors.right: parent.right
    visible: !root.valid
    text: "Enter a number above 0, e.g. 12.5"
    color: "#FF9B8A"
    font.pixelSize: 12
  }
}
