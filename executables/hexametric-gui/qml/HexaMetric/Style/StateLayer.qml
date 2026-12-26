import QtQuick 2.15

/**
* Shows on top of the background of a control that it is hovered or pressed
*/
Rectangle {
  // Any control with `hovered` and `down`
  property Item control

  anchors.fill: parent
  color: Theme.text
  opacity: !control || !control.enabled ? 0
                                        : control.down ? Theme.pressedOpacity
                                                       : control.hovered ? Theme.hoverOpacity : 0

  Behavior on opacity { NumberAnimation { duration: Theme.durationShort } }
}
