import QtQuick 2.15
import QtQuick.Templates 2.15 as T

/**
* Input for a number above 0 with its unit. The value is in SI units, the text
* in the unit that `factor` belongs to.
*/
Item {
  id: root

  property real factor: 1
  property string suffix
  // Common value in SI units, shown as an example in an empty field
  property real example: NaN
  property string name
  // Largest value in SI units
  property real maximum: Infinity

  // NaN if the field is empty or invalid. Use setValue to change it.
  property real value: NaN
  readonly property bool empty: field.text.trim() === ""
  readonly property bool invalid: !empty && !(value > 0)
  readonly property string error: !invalid || !showError
    ? "" : field.text.indexOf(",") >= 0 ? "Use a point for decimals, such as 12.5"
      : maximum < Infinity ? "Enter a number above 0, up to " + toText(maximum) : "Enter a number above 0"

  // Don't complain while the user is still typing, for example "0.5"
  property bool showError: false

  signal edited(real value)

  function setValue(newValue) {
    value = newValue
    showError = false
    field.text = newValue > 0 ? toText(newValue) : ""
  }

  function toText(meters) {
    // Rounding hides binary noise such as 3.9370078740157477
    return String(Number((meters / factor).toPrecision(8)))
  }

  function parse(text) {
    if (!/^\+?(\d+\.?\d*|\.\d+)([eE][-+]?\d+)?$/.test(text.trim())) {
      return NaN
    }
    var number = Number(text) * factor
    return number > 0 && isFinite(number) && number <= maximum ? number : NaN
  }

  width: parent ? parent.width : 0
  height: field.height + (error ? errorLabel.height + Theme.spacingSmall : 0)

  onFactorChanged: {
    if (value > 0) {
      field.text = toText(value)
    }
  }

  T.TextField {
    id: field
    width: parent.width
    height: Theme.controlHeight
    leftPadding: Theme.controlPadding
    rightPadding: suffixLabel.text ? suffixLabel.width + 16 : 10
    horizontalAlignment: TextInput.AlignRight
    verticalAlignment: TextInput.AlignVCenter
    selectByMouse: true
    hoverEnabled: true
    color: root.invalid && root.showError ? Theme.error : enabled ? Theme.text : Theme.textDisabled
    selectionColor: Theme.primaryContainer
    selectedTextColor: Theme.textOnPrimaryContainer
    font.pixelSize: Theme.fontBody
    inputMethodHints: Qt.ImhFormattedNumbersOnly
    Accessible.name: root.name
    Accessible.description: root.error

    onTextEdited: {
      root.value = root.parse(text)
      root.showError = false
      errorTimer.restart()
      root.edited(root.value)
    }
    onEditingFinished: root.showError = true
    onActiveFocusChanged: {
      if (activeFocus && (focusReason === Qt.TabFocusReason || focusReason === Qt.BacktabFocusReason)) {
        selectAll()
      }
      root.showError = !activeFocus
    }

    Timer {
      id: errorTimer
      interval: 800
      onTriggered: root.showError = true
    }

    background: FieldFrame {
      control: field
      invalid: root.invalid && root.showError
    }

    Text {
      anchors.fill: parent
      anchors.leftMargin: field.leftPadding
      anchors.rightMargin: field.rightPadding
      visible: field.text === "" && root.example > 0
      horizontalAlignment: Text.AlignRight
      verticalAlignment: Text.AlignVCenter
      text: "e.g. " + Number((root.example / root.factor).toPrecision(2))
      color: Theme.textMuted
      font.pixelSize: Theme.fontBody
      elide: Text.ElideRight
    }

    Text {
      id: suffixLabel
      anchors.right: parent.right
      anchors.rightMargin: Theme.controlPadding
      anchors.verticalCenter: parent.verticalCenter
      text: root.suffix
      color: field.enabled ? Theme.textSecondary : Theme.textDisabled
      font.pixelSize: Theme.fontBody
    }
  }

  Text {
    id: errorLabel
    anchors.top: field.bottom
    anchors.topMargin: Theme.spacingSmall
    width: parent.width
    visible: root.error !== ""
    text: root.error
    color: Theme.error
    font.pixelSize: Theme.fontSmall
    wrapMode: Text.WordWrap
  }
}
