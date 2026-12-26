import QtQuick 2.15
import QtQuick.Templates 2.15 as T

/**
* Group of controls or values with a title. The line above it is left out for
* the first one.
*/
Column {
  id: root

  property string title
  property bool first: false
  property bool collapsible: false
  property bool expanded: true

  default property alias content: body.data

  // The title was clicked. Change `expanded` in onToggled.
  signal toggled()

  width: parent ? parent.width : 0

  Rectangle {
    width: parent.width
    height: 1
    visible: !root.first
    color: Theme.outlineVariant
  }

  Item {
    width: 1
    height: Theme.spacingSmall
    visible: !root.first
  }

  T.AbstractButton {
    id: header

    // The space around the title belongs to the button
    x: -Theme.spacing
    width: parent.width + 2 * Theme.spacing
    height: Theme.controlHeight
    enabled: root.collapsible
    hoverEnabled: true
    focusPolicy: root.collapsible ? Qt.StrongFocus : Qt.NoFocus
    Accessible.name: root.title
    Accessible.role: root.collapsible ? Accessible.Button : Accessible.Heading
    Accessible.description: !root.collapsible ? "" : root.expanded ? "Expanded" : "Collapsed"
    onClicked: root.toggled()

    background: Rectangle {
      radius: Theme.radius
      color: "transparent"
      border.width: header.visualFocus ? 2 : 0
      border.color: Theme.primary

      StateLayer {
        control: header
        radius: parent.radius
      }
    }

    contentItem: Item {
      Text {
        anchors.fill: parent
        anchors.leftMargin: Theme.spacing
        verticalAlignment: Text.AlignVCenter
        text: root.title
        color: Theme.text
        font.pixelSize: Theme.fontTitle
        font.weight: Font.Medium
        elide: Text.ElideRight
      }

      Icon {
        anchors.right: parent.right
        anchors.rightMargin: Theme.spacingSmall
        anchors.verticalCenter: parent.verticalCenter
        visible: root.collapsible
        name: "chevron"
        color: Theme.textSecondary
        rotation: root.expanded ? 0 : -90

        Behavior on rotation { NumberAnimation { duration: Theme.durationMedium } }
      }
    }
  }

  Item {
    id: frame

    // Only a click is animated, not values that come and go
    property bool animated: false

    width: parent.width
    height: root.expanded ? body.height + Theme.spacingSmall + Theme.spacingMedium : Theme.spacingSmall
    clip: animation.running || !root.expanded

    Behavior on height {
      enabled: frame.animated
      NumberAnimation {
        id: animation
        duration: Theme.durationMedium
        easing.type: Easing.OutCubic
        onRunningChanged: if (!running) frame.animated = false
      }
    }

    Column {
      id: body
      y: Theme.spacingSmall
      width: parent.width
      spacing: Theme.spacing
      // Hidden controls don't get the focus
      visible: root.expanded || animation.running
    }
  }

  onToggled: frame.animated = true
}
