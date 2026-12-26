import QtQuick 2.15
import HexaMetric.Style 1.0 as Hx
import "Format.js" as Format

/**
* Calculated values, costs and the properties of the material
*/
Rectangle {
  id: root

  // Entry of Format.lengthUnits
  property var unit

  readonly property var result: backend.result
  readonly property var material: backend.material
  readonly property bool hasResult: result.mass !== undefined
  readonly property bool hasMaterial: material.density !== undefined
  readonly property bool printed: result.printedMass !== undefined
  readonly property string materialName: hasMaterial
    ? material.family + (material.grade ? ", " + material.grade : "") : ""
  readonly property bool precious: material.fineness !== undefined
  readonly property string metal: hasMaterial ? material.family.toLowerCase() : ""
  readonly property string shape: backend.shapes[backend.shapeIndex] || ""
  readonly property string lengthName: shape === "DXF file" ? "Thickness" : "Length"
  readonly property var massUnit: Format.massUnit(result.mass)
  // Pure metal in an alloy isn't the price of the alloy
  readonly property string costName: precious ? "Pure " + metal + " value" : "Material cost"

  /** The configuration and the results, without thousands separators */
  function rows() {
    var list = []
    function add(name, value, unitName) {
      if (value) {
        list.push([name, value, unitName || ""])
      }
    }
    add("Shape", shape)
    add("File", backend.fileName)
    backend.dimensions.forEach(function (dimension) {
      add(dimension.name, Format.plain(dimension.meters / unit.meters), unit.name)
    })
    add("Material", materialName)
    add("Density", Format.plain(material.density), "kg/m³")
    add("Mass", Format.number(result.mass / massUnit.kilograms, false), massUnit.name)
    if (printed) {
      add("Infill", Format.plain(backend.printInfill * 100), "%")
      add("Printed mass", Format.number(result.printedMass / massUnit.kilograms, false), massUnit.name)
    }
    add("Volume", Format.number(result.volume / Math.pow(unit.bigMeters, 3), false), unit.big + "³")
    add("Surface area", Format.number(result.surfaceArea / Math.pow(unit.bigMeters, 2), false), unit.big + "²")
    if (precious) {
      add("Pure " + metal, Format.number(result.pureMass / massUnit.kilograms, false), massUnit.name)
    }
    add(costName, Format.money(result.cost, false), backend.currency)
    return list
  }

  /** The results as text for other programs */
  function summary() {
    return rows().map(function (row) { return (row[0] + ": " + row[1] + " " + row[2]).trim() }).join("\n")
  }

  /** The results as a table for spreadsheets */
  function csv() {
    return [["Name", "Value", "Unit"]].concat(rows()).map(function (row) {
      return row.map(function (cell) { return "\"" + cell.replace(/"/g, "\"\"") + "\"" }).join(",")
    }).join("\r\n") + "\r\n"
  }

  function celsius(kelvin) {
    return kelvin === undefined ? undefined : Math.round(kelvin - 273.15)
  }

  color: Hx.Theme.surface

  // What is still missing
  Hx.ScrollPane {
    anchors.fill: parent
    visible: !root.hasResult

    Hx.Section {
      first: true
      title: "Results"

      Text {
        width: parent.width
        text: backend.geometryState === "invalid" ? "Correct the geometry to calculate the mass."
                                                  : "The mass is calculated as soon as these inputs are complete."
        color: Hx.Theme.textSecondary
        font.pixelSize: Hx.Theme.fontBody
        lineHeight: 1.2
        // Keeps what follows on whole pixels
        height: Math.ceil(implicitHeight)
        wrapMode: Text.WordWrap
      }

      Item { width: 1; height: 1 }

      Repeater {
        id: steps

        readonly property bool invalid: backend.geometryState === "invalid"
        readonly property bool ready: backend.geometryState === "ready"
        readonly property bool hasShape: backend.shapeIndex >= 0
        readonly property bool hasFile: backend.fileInfo.format !== undefined

        // The ones that the selected geometry and material need, in order
        readonly property var list: [
          {text: "Select geometry", done: hasShape},
          {text: "Import file", done: hasFile, error: backend.fileError !== "", hidden: !backend.needsFile},
          {text: "Enter dimensions", done: ready, error: invalid && backend.fileError === "",
           hidden: hasShape && backend.dimensions.length === 0},
          {text: "Select material", done: backend.materialIndex >= 0},
          {text: backend.customMaterial ? "Enter density" : "Select grade", done: root.hasMaterial}
        ].filter(function (step) { return !step.hidden })
        readonly property int current: list.findIndex(function (step) { return !step.done })

        model: list

        StepRow {
          width: parent.width
          text: modelData.text
          done: modelData.done
          error: modelData.error === true
          current: index === steps.current
        }
      }
    }

    Loader {
      width: parent.width
      active: !root.hasResult
      sourceComponent: materialSection
    }
  }

  Hx.ScrollPane {
    anchors.fill: parent
    visible: root.hasResult

    Item { width: 1; height: Hx.Theme.spacingSmall }

    Rectangle {
      width: parent.width
      height: hero.height + 2 * Hx.Theme.spacingMedium
      radius: Hx.Theme.radiusLarge
      color: Hx.Theme.primaryContainer
      Accessible.role: Accessible.StaticText
      Accessible.name: "Mass: " + massLabel.text + " " + root.massUnit.name

      Column {
        id: hero
        x: Hx.Theme.spacingLarge
        y: Hx.Theme.spacingMedium
        width: parent.width - 2 * x

        Text {
          text: "Mass"
          color: Hx.Theme.textOnPrimaryContainer
          font.pixelSize: Hx.Theme.fontBody
          font.weight: Font.Medium
        }

        Row {
          spacing: 6

          Text {
            id: massLabel
            width: Math.min(implicitWidth, hero.width - massUnitLabel.width - parent.spacing)
            text: Format.number(root.result.mass / root.massUnit.kilograms)
            color: Hx.Theme.textOnPrimaryContainer
            font.pixelSize: Hx.Theme.fontDisplay
            font.weight: Font.Medium
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: Hx.Theme.fontHeadline
          }

          Text {
            id: massUnitLabel
            anchors.baseline: massLabel.baseline
            text: root.massUnit.name
            color: Hx.Theme.textOnPrimaryContainer
            font.pixelSize: Hx.Theme.fontHeadline
          }
        }

        Text {
          width: parent.width
          text: root.materialName
          color: Hx.Theme.textOnPrimaryContainer
          opacity: 0.85
          font.pixelSize: Hx.Theme.fontSmall
          elide: Text.ElideRight
        }
      }
    }

    Item { width: 1; height: Hx.Theme.spacingMedium }

    Column {
      width: parent.width
      spacing: Hx.Theme.spacing

      Hx.ValueRow {
        label: "Volume"
        value: Format.number(Format.scaled(root.result.volume, Math.pow(root.unit.bigMeters, 3)))
        unit: root.unit.big + "³"
      }

      Hx.ValueRow {
        label: "Surface area"
        value: Format.number(Format.scaled(root.result.surfaceArea, Math.pow(root.unit.bigMeters, 2)))
        unit: root.unit.big + "²"
      }

      Hx.ValueRow {
        // Only useful for bars and profiles
        visible: !backend.needsFile
        label: "Mass per meter"
        value: Format.number(root.result.massPerLength)
        unit: "kg/m"
      }
    }

    Item { width: 1; height: Hx.Theme.spacingMedium }

    PanelSection {
      visible: backend.printable
      name: "Print"
      title: "3D print"

      Hx.FormRow {
        label: "Infill"

        Hx.NumberInput {
          id: infillInput
          name: "Infill"
          suffix: "%"
          factor: 0.01
          maximum: 1
          example: 0.2
          Component.onCompleted: setValue(backend.printInfill)
          onEdited: backend.setPrintInfill(value)
        }
      }

      Hx.FormRow {
        label: "Shell"

        Hx.NumberInput {
          id: shellInput
          name: "Shell thickness"
          suffix: root.unit.name
          factor: root.unit.meters
          example: 0.0012
          Component.onCompleted: setValue(backend.printShell)
          onEdited: backend.setPrintShell(value > 0 ? value : 0)
        }
      }

      Connections {
        target: backend
        function onPrintChanged() {
          infillInput.setValue(backend.printInfill)
          shellInput.setValue(backend.printShell)
        }
      }

      Hx.ValueRow {
        visible: root.printed
        emphasized: true
        label: "Printed mass"
        value: Format.number(Format.scaled(root.result.printedMass, root.massUnit.kilograms))
        unit: root.massUnit.name
      }

      Hx.Message {
        text: root.printed ? "Estimate without supports. Your slicer gives the exact value."
                           : "Enter the infill to estimate the mass of a printed part."
      }
    }

    PanelSection {
      name: "Cost"
      title: root.precious ? "Precious metal value" : "Material cost"

      Text {
        text: root.precious ? "Price of pure " + root.metal : "Price of the material"
        color: Hx.Theme.textSecondary
        font.pixelSize: Hx.Theme.fontBody
      }

      Row {
        width: parent.width
        spacing: 6

        Hx.NumberInput {
          id: priceInput
          width: parent.width - currencyBox.width - priceUnitBox.width - 2 * parent.spacing
          name: "Price"
          onEdited: backend.setPrice(value > 0 ? value : 0)
          Component.onCompleted: setValue(backend.price)

          Connections {
            target: backend
            function onPriceChanged() { priceInput.setValue(backend.price) }
          }
        }

        Hx.ComboBox {
          id: currencyBox
          width: 72
          model: Format.currencies
          selectedIndex: model.indexOf(backend.currency)
          Accessible.name: "Currency"
          onActivated: backend.currency = model[index]
        }

        Hx.ComboBox {
          id: priceUnitBox
          readonly property var units: ["g", "ozt", "kg"]

          width: 86
          model: ["per g", "per ozt", "per kg"]
          selectedIndex: units.indexOf(backend.priceUnit)
          Accessible.name: "Price unit"
          onActivated: backend.priceUnit = units[index]
        }
      }

      Hx.ValueRow {
        visible: root.precious
        label: "Pure " + root.metal + " (" + Format.plain(root.material.fineness * 100) + " %)"
        value: Format.number(Format.scaled(root.result.pureMass, root.massUnit.kilograms))
        unit: root.massUnit.name
      }

      Hx.ValueRow {
        visible: root.result.cost !== undefined
        emphasized: true
        // The title of the section already says which cost
        label: root.precious ? root.costName : "Total"
        value: Format.money(root.result.cost)
        unit: backend.currency
      }

      Hx.Message {
        text: root.precious
              ? root.result.cost === undefined
                ? "Enter the price of pure " + root.metal + " to estimate the value of the metal content."
                : "Value of the pure " + root.metal + " content, not the price of the alloy or the finished part."
              : root.result.cost === undefined
                ? "Enter a price to calculate the cost."
                : (root.printed ? "Printed mass" : "Mass") + " × your price. Work and waste are not included."
      }
    }

    PanelSection {
      visible: root.result.massPerLength !== undefined && !root.printed
      name: "Target"
      title: root.lengthName + " for a target mass"

      Row {
        width: parent.width
        spacing: 6

        Hx.NumberInput {
          id: targetMass
          width: parent.width - targetUnitBox.width - parent.spacing
          name: "Target mass"
          factor: targetUnitBox.selectedIndex === 0 ? 0.001 : 1
          example: root.hasResult ? root.result.mass : NaN

          Connections {
            target: backend
            function onWasReset() {
              targetMass.setValue(NaN)
              targetUnitBox.chosenIndex = -1
            }
          }
        }

        Hx.ComboBox {
          id: targetUnitBox

          // The unit of the mass, until the user wants another one
          property int chosenIndex: -1

          width: 72
          model: ["g", "kg"]
          selectedIndex: chosenIndex >= 0 ? chosenIndex : root.massUnit.name === "g" ? 0 : 1
          Accessible.name: "Unit of the target mass"
          onActivated: chosenIndex = index
        }
      }

      Hx.ValueRow {
        visible: targetMass.value > 0
        emphasized: true
        label: root.lengthName
        value: Format.number(targetMass.value / root.result.massPerLength / root.unit.meters)
        unit: root.unit.name
      }
    }

    Loader {
      width: parent.width
      active: root.hasResult
      sourceComponent: materialSection
    }
  }

  Component {
    id: materialSection

    PanelSection {
      width: parent ? parent.width : 0
      visible: root.hasMaterial
      name: "Material"
      title: "Material properties"

      Repeater {
        // Only what is known
        model: [
          ["Density", Format.grouped(root.material.density), "kg/m³"],
          ["Melting starts at", Format.grouped(root.celsius(root.material.meltingPoint)), "°C"],
          ["Glass transition", Format.grouped(root.celsius(root.material.glassTransition)), "°C"],
          ["Elastic modulus", Format.plain(Format.scaled(root.material.elasticModulus, 1e9)), "GPa"],
          ["Poisson's ratio", Format.plain(root.material.poissonsRatio), ""],
          ["Thermal conductivity", Format.plain(root.material.thermalConductivity), "W/(m·K)"]
        ].filter(function (row) { return row[1] !== "" })

        Hx.ValueRow {
          label: modelData[0]
          value: modelData[1]
          unit: modelData[2]
        }
      }

      Text {
        width: parent.width
        visible: root.hasMaterial && root.material.source !== ""
        text: visible ? "Typical values from " + Format.links(root.material.source) : ""
        textFormat: Text.StyledText
        wrapMode: Text.WordWrap
        color: Hx.Theme.textMuted
        linkColor: Hx.Theme.primary
        font.pixelSize: Hx.Theme.fontSmall
        onLinkActivated: Qt.openUrlExternally(link)

        HoverHandler { cursorShape: parent.hoveredLink ? Qt.PointingHandCursor : Qt.ArrowCursor }
      }
    }
  }
}
