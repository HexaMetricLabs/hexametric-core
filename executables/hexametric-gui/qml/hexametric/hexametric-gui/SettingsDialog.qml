import QtQuick 2.15
import HexaMetric.Style 1.0 as Hx
import "Format.js" as Format

/**
* Settings that are kept between sessions
*/
Hx.Dialog {
  id: root

  property int unitIndex
  // "system", "light" or "dark"
  property string theme

  signal unitSelected(int index)
  signal themeSelected(string theme)

  title: "Settings"

  contentItem: Column {
    spacing: Hx.Theme.spacingMedium

    Hx.FormRow {
      label: "Theme"

      Hx.SegmentedControl {
        readonly property var themes: ["system", "light", "dark"]

        name: "Theme"
        outlined: true
        options: [{text: "System"}, {text: "Light"}, {text: "Dark"}]
        selectedIndex: themes.indexOf(root.theme)
        onActivated: root.themeSelected(themes[index])
      }
    }

    Hx.FormRow {
      label: "Length unit"

      Hx.ComboBox {
        width: 100
        model: Format.lengthUnits.map(function (unit) { return unit.name })
        selectedIndex: root.unitIndex
        Accessible.name: "Length unit"
        onActivated: root.unitSelected(index)
      }
    }

    Hx.FormRow {
      label: "Currency"

      Hx.ComboBox {
        width: 100
        model: Format.currencies
        selectedIndex: model.indexOf(backend.currency)
        Accessible.name: "Currency"
        onActivated: backend.currency = model[index]
      }
    }

    Hx.Message { text: "Prices are stored for each currency. They are not converted." }
  }
}
