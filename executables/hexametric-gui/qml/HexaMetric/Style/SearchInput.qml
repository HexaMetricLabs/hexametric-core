import QtQuick 2.15
import QtQuick.Window 2.15
import QtQuick.Templates 2.15 as T

/**
* Text field that lists matching entries below it
*
* Set `results` to entries with a `title` and a `detail` in `onSearched`.
*/
T.TextField {
  id: root

  property var results: []

  signal searched(string text)
  signal selected(var entry)

  function choose(index) {
    if (index < 0 || index >= results.length) {
      return
    }
    var entry = results[index]
    clear()
    results = []
    selected(entry)
  }

  implicitWidth: 120
  implicitHeight: Theme.controlHeight
  leftPadding: 8
  rightPadding: 8
  verticalAlignment: TextInput.AlignVCenter
  selectByMouse: true
  hoverEnabled: true
  color: enabled ? Theme.text : Theme.textDisabled
  selectionColor: Theme.accentFill
  selectedTextColor: Theme.textOnAccent
  font.pixelSize: Theme.fontBody

  onTextEdited: {
    searched(text)
    list.currentIndex = results.length > 0 ? 0 : -1
  }
  onActiveFocusChanged: if (activeFocus && text) searched(text)

  Keys.onDownPressed: list.incrementCurrentIndex()
  Keys.onUpPressed: list.decrementCurrentIndex()
  Keys.onReturnPressed: choose(list.currentIndex)
  Keys.onEnterPressed: choose(list.currentIndex)
  Keys.onEscapePressed: {
    clear()
    results = []
  }

  background: Rectangle {
    radius: Theme.radius
    color: root.enabled ? Theme.field : "transparent"
    border.width: root.activeFocus ? 2 : 1
    border.color: root.activeFocus ? Theme.accent : root.hovered ? Theme.controlBorderHover : Theme.controlBorder
  }

  Text {
    anchors.fill: parent
    anchors.leftMargin: root.leftPadding
    anchors.rightMargin: root.rightPadding
    visible: root.text === ""
    verticalAlignment: Text.AlignVCenter
    text: root.placeholderText
    color: Theme.textMuted
    font.pixelSize: Theme.fontBody
    font.italic: true
    elide: Text.ElideRight
  }

  T.Popup {
    y: root.height + 2
    // Wide enough for the longest names
    width: Math.max(root.width, 260)
    height: Math.min(contentItem.implicitHeight + 2 * padding, 300, root.Window.height - 2 * margins)
    margins: 8
    padding: 1
    // The field keeps the focus, so that the user can go on typing
    focus: false
    closePolicy: T.Popup.NoAutoClose
    visible: root.activeFocus && root.text.trim() !== ""

    contentItem: ListView {
      id: list
      clip: true
      implicitHeight: count > 0 ? contentHeight : 26
      model: root.results
      boundsBehavior: Flickable.StopAtBounds
      highlightMoveDuration: 0

      T.ScrollBar.vertical: ScrollIndicator {}

      delegate: T.ItemDelegate {
        id: entry
        width: ListView.view ? ListView.view.width : 0
        height: 26
        hoverEnabled: true
        focusPolicy: Qt.NoFocus
        text: modelData.title
        Accessible.name: modelData.title + ", " + modelData.detail
        onHoveredChanged: if (hovered) list.currentIndex = index
        onClicked: root.choose(index)

        contentItem: Item {
          Text {
            id: detail
            anchors.right: parent.right
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            text: modelData.detail
            color: Theme.textSecondary
            font.pixelSize: Theme.fontSmall
          }

          Text {
            anchors.left: parent.left
            anchors.leftMargin: 8
            anchors.right: detail.left
            anchors.rightMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            text: modelData.title
            color: Theme.text
            font.pixelSize: Theme.fontBody
            elide: Text.ElideRight
          }
        }

        background: Rectangle {
          color: entry.ListView.isCurrentItem ? Theme.accentFill : "transparent"
        }
      }

      Text {
        x: 8
        height: 26
        visible: list.count === 0
        verticalAlignment: Text.AlignVCenter
        text: "Nothing found"
        color: Theme.textMuted
        font.pixelSize: Theme.fontBody
      }
    }

    background: Rectangle {
      color: Theme.surface
      border.color: Theme.controlBorder
      radius: Theme.radius
    }
  }
}
