import QtQuick 2.15

/**
* Outline of all inputs and drop-down lists
*/
Rectangle {
  // The control that this is the background of
  property Item control
  property bool invalid: false

  radius: Theme.radiusSmall
  color: "transparent"
  border.width: control.activeFocus ? 2 : 1
  border.color: invalid ? Theme.error
                        : control.activeFocus ? Theme.primary
                                              : !control.enabled ? Theme.outlineVariant
                                                                 : control.hovered ? Theme.text : Theme.outline

  Behavior on border.color { ColorAnimation { duration: Theme.durationShort } }
}
