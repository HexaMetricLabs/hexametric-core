import QtQuick 2.15
import QtQuick.Templates 2.15 as T

/**
* Line between groups of actions in a menu
*/
T.MenuSeparator {
  implicitWidth: 232
  implicitHeight: 9
  verticalPadding: 4

  contentItem: Rectangle { color: Theme.outlineVariant }
}
