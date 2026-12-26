import QtQuick 2.15
import QtQuick.Window 2.15
import QtQuick.Templates 2.15 as T

/**
* Drop-down list that can have no selection
*
* Bind `selectedIndex` to the application state and change the state in
* `onActivated`. The list then always shows what is really selected.
*/
T.ComboBox {
  id: root

  property int selectedIndex: -1
  property string placeholder
  // Name of an icon for each entry, or empty
  property var icons: []

  function showSelection() {
    currentIndex = selectedIndex
  }

  implicitWidth: 120
  implicitHeight: Theme.controlHeight
  leftPadding: Theme.controlPadding
  rightPadding: 28
  hoverEnabled: true
  font.pixelSize: Theme.fontBody
  displayText: selectedIndex >= 0 && selectedIndex < count ? textAt(selectedIndex) : placeholder

  onSelectedIndexChanged: showSelection()
  // Qt selects the first entry of a new list on its own
  onModelChanged: Qt.callLater(showSelection)
  onCurrentIndexChanged: if (currentIndex !== selectedIndex) Qt.callLater(showSelection)
  Component.onCompleted: showSelection()

  contentItem: Item {
    Icon {
      id: selectedIcon
      anchors.verticalCenter: parent.verticalCenter
      visible: name !== ""
      name: root.icons[root.selectedIndex] || ""
      color: root.enabled ? Theme.primary : Theme.textDisabled
    }

    Text {
      anchors.fill: parent
      anchors.leftMargin: selectedIcon.visible ? selectedIcon.width + Theme.spacing : 0
      text: root.displayText
      font: root.font
      color: !root.enabled ? Theme.textDisabled : root.selectedIndex < 0 ? Theme.textMuted : Theme.text
      verticalAlignment: Text.AlignVCenter
      elide: Text.ElideRight
    }
  }

  indicator: Icon {
    x: root.width - width - 6
    y: (root.height - height) / 2
    name: "chevron"
    color: root.enabled ? Theme.textSecondary : Theme.textDisabled
  }

  background: FieldFrame { control: root }

  delegate: T.ItemDelegate {
    id: entry
    width: ListView.view ? ListView.view.width : 0
    height: Theme.controlHeightSmall
    leftPadding: 6
    rightPadding: 24
    text: modelData
    font: root.font
    hoverEnabled: true
    highlighted: root.highlightedIndex === index

    contentItem: Item {
      Icon {
        id: entryIcon
        anchors.verticalCenter: parent.verticalCenter
        visible: name !== ""
        name: root.icons[index] || ""
        color: index === root.selectedIndex ? Theme.textOnPrimaryContainer : Theme.textSecondary
      }

      Text {
        anchors.fill: parent
        anchors.leftMargin: entryIcon.visible ? entryIcon.width + Theme.spacing : 0
        text: entry.text
        font: entry.font
        color: index === root.selectedIndex ? Theme.textOnPrimaryContainer : Theme.text
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
      }
    }

    background: Rectangle {
      radius: Theme.radiusSmall
      color: index === root.selectedIndex ? Theme.primaryContainer : "transparent"

      Rectangle {
        anchors.fill: parent
        radius: parent.radius
        color: Theme.text
        opacity: entry.highlighted ? Theme.hoverOpacity : 0
      }

      Icon {
        anchors.right: parent.right
        anchors.rightMargin: 6
        anchors.verticalCenter: parent.verticalCenter
        width: 14
        visible: index === root.selectedIndex
        name: "check"
        color: Theme.textOnPrimaryContainer
      }
    }
  }

  popup: T.Popup {
    y: root.height + 4
    width: root.width
    height: Math.min(contentItem.implicitHeight + 2 * padding, 520, root.Window.height - 2 * margins)
    margins: 8
    padding: 4

    enter: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.durationShort } }

    contentItem: ListView {
      clip: true
      implicitHeight: contentHeight
      model: root.delegateModel
      currentIndex: root.highlightedIndex
      boundsBehavior: Flickable.StopAtBounds
      highlightMoveDuration: 0

      T.ScrollBar.vertical: ScrollIndicator {}
    }

    background: FloatingSurface {}
  }
}
