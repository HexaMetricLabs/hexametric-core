import QtQuick 2.15
import QtQuick.Window 2.15
import QtQuick.Templates 2.15 as T

/**
* Flat drop-down list that can have no selection
*
* Bind `selectedIndex` to the application state and change the state in
* `onActivated`. The list then always shows what is really selected.
*/
T.ComboBox {
  id: root

  property int selectedIndex: -1
  property string placeholder

  function showSelection() {
    currentIndex = selectedIndex
  }

  implicitWidth: 120
  implicitHeight: Theme.controlHeight
  leftPadding: 8
  rightPadding: 26
  hoverEnabled: true
  font.pixelSize: Theme.fontBody
  displayText: selectedIndex >= 0 && selectedIndex < count ? textAt(selectedIndex) : placeholder

  onSelectedIndexChanged: showSelection()
  // Qt selects the first entry of a new list on its own
  onModelChanged: Qt.callLater(showSelection)
  onCurrentIndexChanged: if (currentIndex !== selectedIndex) Qt.callLater(showSelection)
  Component.onCompleted: showSelection()

  contentItem: Text {
    text: root.displayText
    font: root.font
    color: !root.enabled ? Theme.textDisabled : root.selectedIndex < 0 ? Theme.textMuted : Theme.text
    verticalAlignment: Text.AlignVCenter
    elide: Text.ElideRight
  }

  indicator: Icon {
    x: root.width - width - 6
    y: (root.height - height) / 2
    name: "chevron"
    color: root.enabled ? Theme.textSecondary : Theme.textDisabled
  }

  background: Rectangle {
    radius: Theme.radius
    color: !root.enabled ? "transparent" : root.hovered || root.down ? Theme.controlHover : Theme.control
    border.width: root.activeFocus ? 2 : 1
    border.color: root.activeFocus ? Theme.accent : root.enabled ? Theme.controlBorder : Theme.separator
  }

  delegate: T.ItemDelegate {
    id: entry
    width: ListView.view ? ListView.view.width : 0
    height: 26
    leftPadding: 8
    rightPadding: 26
    text: modelData
    font: root.font
    hoverEnabled: true
    highlighted: root.highlightedIndex === index

    contentItem: Text {
      text: entry.text
      font: entry.font
      color: Theme.text
      verticalAlignment: Text.AlignVCenter
      elide: Text.ElideRight
    }

    background: Rectangle {
      color: entry.highlighted ? Theme.accentFill : "transparent"

      Icon {
        anchors.right: parent.right
        anchors.rightMargin: 8
        anchors.verticalCenter: parent.verticalCenter
        width: 12
        visible: index === root.selectedIndex
        name: "check"
      }
    }
  }

  popup: T.Popup {
    y: root.height + 2
    width: root.width
    height: Math.min(contentItem.implicitHeight + 2 * padding, 400, root.Window.height - 2 * margins)
    margins: 8
    padding: 1

    contentItem: ListView {
      clip: true
      implicitHeight: contentHeight
      model: root.delegateModel
      currentIndex: root.highlightedIndex
      boundsBehavior: Flickable.StopAtBounds
      highlightMoveDuration: 0

      T.ScrollBar.vertical: ScrollIndicator {}
    }

    background: Rectangle {
      color: Theme.surface
      border.color: Theme.controlBorder
      radius: Theme.radius
    }
  }
}
