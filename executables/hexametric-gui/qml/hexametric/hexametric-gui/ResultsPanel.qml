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

  /** The results as text for other programs, without thousands separators */
  function summary() {
    var lines = ["Shape: " + shape + (backend.fileName ? ", " + backend.fileName : "")]
    backend.dimensions.forEach(function (dimension) {
      lines.push(dimension.name + ": " + Format.plain(dimension.meters / unit.meters) + " " + unit.name)
    })
    function add(name, text, unitName) {
      if (text) {
        lines.push(name + ": " + text + " " + unitName)
      }
    }
    lines.push("Material: " + materialName)
    add("Mass", Format.number(result.mass / massUnit.kilograms, false), massUnit.name)
    if (printed) {
      add("Printed mass", Format.number(result.printedMass / massUnit.kilograms, false),
          massUnit.name + " with " + Format.plain(backend.printInfill * 100) + " % infill")
    }
    add("Volume", Format.number(result.volume / Math.pow(unit.bigMeters, 3), false), unit.big + "³")
    add("Surface area", Format.number(result.surfaceArea / Math.pow(unit.bigMeters, 2), false), unit.big + "²")
    if (precious) {
      add("Pure " + metal, Format.number(result.pureMass / massUnit.kilograms, false), massUnit.name)
    }
    add("Material cost", Format.money(result.cost, false), backend.currency)
    return lines.join("\n")
  }

  color: Hx.Theme.surface

  Hx.ScrollPane {
    anchors.fill: parent

    // Without a result
    Hx.SectionHeader {
      first: true
      visible: !root.hasResult
      text: "Results"
    }

    Item {
      width: parent.width
      height: emptyState.height + 2 * Hx.Theme.spacingSection
      visible: !root.hasResult

      Hx.EmptyState {
        id: emptyState
        anchors.centerIn: parent
        width: Math.min(parent.width, 240)
        iconName: "result"
        title: "No calculation available"
        text: backend.empty ? "Complete the geometry and material configuration to calculate results."
                            : backend.geometryState === "invalid"
                              ? "Correct the geometry to calculate results." : "Next: " + backend.nextStep
      }
    }

    // With a result
    Hx.SectionHeader {
      first: true
      visible: root.hasResult
      text: "Mass"
    }

    Row {
      visible: root.hasResult
      spacing: 6

      Text {
        id: massLabel
        text: root.hasResult ? Format.number(root.result.mass / root.massUnit.kilograms) : ""
        color: Hx.Theme.text
        font.pixelSize: Hx.Theme.fontHero
        font.weight: Font.DemiBold
        Accessible.role: Accessible.StaticText
        Accessible.name: "Mass: " + text + " " + root.massUnit.name
      }

      Text {
        anchors.baseline: massLabel.baseline
        text: root.massUnit.name
        color: Hx.Theme.textSecondary
        font.pixelSize: Hx.Theme.fontResult
      }
    }

    Hx.ValueRow {
      visible: root.hasResult
      label: "Volume"
      value: Format.number(Format.scaled(root.result.volume, Math.pow(root.unit.bigMeters, 3)))
      unit: root.unit.big + "³"
    }

    Hx.ValueRow {
      visible: root.hasResult
      label: "Surface area"
      value: Format.number(Format.scaled(root.result.surfaceArea, Math.pow(root.unit.bigMeters, 2)))
      unit: root.unit.big + "²"
    }

    Hx.ValueRow {
      // Only useful for bars and profiles
      visible: root.hasResult && !backend.needsFile
      label: "Mass per meter"
      value: Format.number(root.result.massPerLength)
      unit: "kg/m"
    }

    // 3D print
    Hx.SectionHeader {
      visible: root.hasResult && backend.printable
      text: "3D print"
    }

    Hx.FormRow {
      visible: root.hasResult && backend.printable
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
      visible: root.hasResult && backend.printable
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
      visible: root.hasResult && root.printed
      emphasized: true
      label: "Printed mass"
      value: Format.number(Format.scaled(root.result.printedMass, root.massUnit.kilograms))
      unit: root.massUnit.name
    }

    Hx.Message {
      visible: root.hasResult && backend.printable
      text: root.printed ? "Estimate without supports. Your slicer gives the exact value."
                         : "Enter the infill to estimate the mass of a printed part."
    }

    // Cost
    Hx.SectionHeader {
      visible: root.hasResult
      text: "Material cost"
    }

    Text {
      visible: root.hasResult
      text: root.precious ? "Price of pure " + root.metal : "Price of the material"
      color: Hx.Theme.textSecondary
      font.pixelSize: Hx.Theme.fontBody
    }

    Row {
      width: parent.width
      visible: root.hasResult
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
        width: 66
        model: ["EUR", "USD", "GBP", "CHF"]
        selectedIndex: model.indexOf(backend.currency)
        Accessible.name: "Currency"
        onActivated: backend.currency = model[index]
      }

      Hx.ComboBox {
        id: priceUnitBox
        readonly property var units: ["g", "ozt", "kg"]

        width: 84
        model: ["per g", "per ozt", "per kg"]
        selectedIndex: units.indexOf(backend.priceUnit)
        Accessible.name: "Price unit"
        onActivated: backend.priceUnit = units[index]
      }
    }

    Hx.ValueRow {
      visible: root.hasResult && root.precious
      label: "Pure " + root.metal + " (" + Format.plain(root.material.fineness * 100) + " %)"
      value: Format.number(Format.scaled(root.result.pureMass, root.massUnit.kilograms))
      unit: root.massUnit.name
    }

    Hx.ValueRow {
      visible: root.hasResult && root.result.cost !== undefined
      emphasized: true
      label: "Cost"
      value: Format.money(root.result.cost)
      unit: backend.currency
    }

    Hx.Message {
      visible: root.hasResult
      text: root.result.cost === undefined
            ? "Enter a price to calculate the cost."
            : root.precious
              ? "Pure " + root.metal + " content × your price. Other metals in the alloy, work and waste are not included."
              : (root.printed ? "Printed mass" : "Mass") + " × your price. Work and waste are not included."
    }

    // Length for a mass
    Hx.SectionHeader {
      visible: root.hasResult && root.result.massPerLength !== undefined && !root.printed
      text: root.lengthName + " for a target mass"
    }

    Row {
      width: parent.width
      visible: root.hasResult && root.result.massPerLength !== undefined && !root.printed
      spacing: 6

      Hx.NumberInput {
        id: targetMass
        width: parent.width - targetUnitBox.width - parent.spacing
        name: "Target mass"
        factor: targetUnitBox.selectedIndex === 0 ? 0.001 : 1

        Connections {
          target: backend
          function onWasReset() { targetMass.setValue(NaN) }
        }
      }

      Hx.ComboBox {
        id: targetUnitBox
        width: 84
        model: ["g", "kg"]
        selectedIndex: Number(backend.uiSetting("targetUnit", 1))
        Accessible.name: "Unit of the target mass"
        onActivated: {
          selectedIndex = index
          backend.setUiSetting("targetUnit", index)
        }
      }
    }

    Hx.ValueRow {
      visible: root.hasResult && root.result.massPerLength !== undefined && !root.printed && targetMass.value > 0
      emphasized: true
      label: root.lengthName
      value: Format.number(targetMass.value / root.result.massPerLength / root.unit.meters)
      unit: root.unit.name
    }

    // Material
    Hx.SectionHeader {
      visible: root.hasMaterial
      text: "Material properties"
    }

    Text {
      width: parent.width
      visible: root.hasMaterial
      text: root.materialName
      color: Hx.Theme.textSecondary
      font.pixelSize: Hx.Theme.fontBody
      elide: Text.ElideRight
    }

    Hx.ValueRow {
      visible: root.hasMaterial
      label: "Density"
      value: Format.plain(root.material.density)
      unit: "kg/m³"
    }

    Hx.ValueRow {
      visible: root.hasMaterial
      label: "Melting starts at"
      value: root.material.meltingPoint === undefined
             ? "" : String(Math.round(root.material.meltingPoint - 273.15))
      unit: "°C"
    }

    Hx.ValueRow {
      visible: root.hasMaterial && root.material.glassTransition !== undefined
      label: "Glass transition"
      value: root.material.glassTransition === undefined
             ? "" : String(Math.round(root.material.glassTransition - 273.15))
      unit: "°C"
    }

    Hx.ValueRow {
      visible: root.hasMaterial
      label: "Elastic modulus"
      value: Format.plain(Format.scaled(root.material.elasticModulus, 1e9))
      unit: "GPa"
    }

    Hx.ValueRow {
      visible: root.hasMaterial
      label: "Poisson's ratio"
      value: Format.plain(root.material.poissonsRatio)
    }

    Hx.ValueRow {
      visible: root.hasMaterial
      label: "Thermal conductivity"
      value: Format.plain(root.material.thermalConductivity)
      unit: "W/(m·K)"
    }

    Text {
      width: parent.width
      visible: root.hasMaterial && root.material.source !== ""
      text: root.hasMaterial ? "Typical values from " + Format.links(root.material.source) : ""
      textFormat: Text.StyledText
      wrapMode: Text.WordWrap
      color: Hx.Theme.textMuted
      linkColor: Hx.Theme.accent
      font.pixelSize: Hx.Theme.fontSmall
      onLinkActivated: Qt.openUrlExternally(link)

      HoverHandler { cursorShape: parent.hoveredLink ? Qt.PointingHandCursor : Qt.ArrowCursor }
    }
  }
}
