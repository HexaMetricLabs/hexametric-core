import QtQuick 2.15
import HexaMetric.Style 1.0 as Hx

/**
* Version, maker and licenses of the application
*/
Hx.Dialog {
  function link(address) {
    return "<a href=\"" + address + "\">" + address.replace("https://", "").replace(/\/$/, "") + "</a>"
  }

  title: "About HexaMetric"
  implicitWidth: 440

  contentItem: Column {
    spacing: Hx.Theme.spacingMedium

    Row {
      width: parent.width
      spacing: Hx.Theme.spacingLarge

      Hx.Logo { width: 48 }

      Column {
        width: parent.width - 48 - parent.spacing
        anchors.verticalCenter: parent.verticalCenter
        spacing: Hx.Theme.spacingSmall

        Text {
          text: "HexaMetric " + Qt.application.version
          color: Hx.Theme.text
          font.pixelSize: Hx.Theme.fontTitle
          font.weight: Font.Medium
        }

        Text {
          text: "An open-source engineering initiative by Supersonic Bee"
          color: Hx.Theme.textSecondary
          font.pixelSize: Hx.Theme.fontBody
        }
      }
    }

    Text {
      width: parent.width
      text: "Calculates the mass, cost and other properties of a part from its geometry and material. Material values are typical values. Check them before you rely on a result."
      color: Hx.Theme.textSecondary
      font.pixelSize: Hx.Theme.fontBody
      lineHeight: 1.2
      // Keeps what follows on whole pixels
      height: Math.ceil(implicitHeight)
      wrapMode: Text.WordWrap
    }

    Rectangle {
      width: parent.width
      height: 1
      color: Hx.Theme.outlineVariant
    }

    Repeater {
      model: [
        ["Website", link("https://hexametric.supersonicbee.com/")],
        ["Source code", link("https://github.com/hexametriclabs")],
        ["Developer", link("https://supersonicbee.com/")],
        ["Contact", "<a href=\"mailto:contact@supersonicbee.com\">contact@supersonicbee.com</a>"],
        ["License", "MIT, © 2023 Supersonic Bee LLC"],
        ["Built with", "Qt 5 (LGPL 3) and Roboto (Apache 2.0)"]
      ]

      Item {
        width: parent.width
        height: 18

        Text {
          width: Hx.Theme.labelWidth
          anchors.verticalCenter: parent.verticalCenter
          text: modelData[0]
          color: Hx.Theme.textSecondary
          font.pixelSize: Hx.Theme.fontBody
        }

        Text {
          x: Hx.Theme.labelWidth
          anchors.verticalCenter: parent.verticalCenter
          text: modelData[1]
          textFormat: Text.StyledText
          color: Hx.Theme.text
          linkColor: Hx.Theme.primary
          font.pixelSize: Hx.Theme.fontBody
          onLinkActivated: Qt.openUrlExternally(link)

          HoverHandler { cursorShape: parent.hoveredLink ? Qt.PointingHandCursor : Qt.ArrowCursor }
        }
      }
    }
  }
}
