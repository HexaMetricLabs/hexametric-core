import QtQuick 2.15
import QtQuick.Window 2.15
import QtQuick.Controls 2.15

/**
* HexaMetric GUI Main Window: inputs, drawing of the part and results
*/
ApplicationWindow {
  id: root

  // Results use the larger unit that belongs to the selected length unit
  readonly property var units: [
    {name: "mm", meters: 0.001, big: "cm", bigMeters: 0.01},
    {name: "cm", meters: 0.01, big: "cm", bigMeters: 0.01},
    {name: "m", meters: 1, big: "m", bigMeters: 1},
    {name: "in", meters: 0.0254, big: "in", bigMeters: 0.0254}
  ]
  readonly property var unit: units[unitBox.currentIndex]
  readonly property var result: backend.result

  readonly property string shape: backend.shapes[backend.shapeIndex]
  readonly property bool precious: result.fineness !== undefined
  readonly property string massText: massWithUnit(result.mass)
  readonly property string costText: result.cost === undefined
    ? "–" : result.cost.toLocaleString(Qt.locale("en_US"), "f", 2) + " " + backend.currency
  readonly property string volumeText:
    format(scaled(result.volume, Math.pow(unit.bigMeters, 3)), unit.big + "³")
  readonly property string areaText:
    format(scaled(result.surfaceArea, Math.pow(unit.bigMeters, 2)), unit.big + "²")

  // Light parts are shown in grams
  function massWithUnit(value) {
    return value !== undefined && value < 1 ? format(value * 1000, "g") : format(value, "kg")
  }

  // Color of the part in the 3D view
  function materialColor(family, grade) {
    if (family === "Gold") {
      return grade.indexOf("White") >= 0 ? "#D9D6CC" : grade.indexOf("Rose") >= 0 ? "#D9A07E" : "#DDB345"
    }
    var colors = {
      "Alloy copper": "#C27F55", "Copper": "#C8754A", "Brass": "#CDAE55", "Bronze": "#B08345",
      "Silver": "#D5D8DC", "Platinum": "#C9CCCE", "Palladium": "#BFC2C4", "Plastic": "#6F9FC8",
      "Aluminium": "#B9C1C9", "Titanium": "#9A9CA3"
    }
    return colors[family] || "#9DA8B3"
  }

  function scaled(value, factor) {
    return value === undefined ? undefined : value / factor
  }

  function format(value, unitName) {
    if (value === undefined) {
      return "–"
    }
    var size = Math.abs(value)
    var text
    if (size >= 1e7 || size < 1e-3) {
      text = value.toExponential(3)
    } else if (size >= 1000) {
      text = value.toFixed(1)
    } else if (size >= 1) {
      text = value.toFixed(3)
    } else {
      text = value.toPrecision(4)
    }
    return text + " " + unitName
  }

  // Material values are shown as stored, without padding zeros
  function plain(value, unitName) {
    return value === undefined ? "–"
                               : Number(value.toPrecision(6)) + (unitName ? " " + unitName : "")
  }

  function lengthText(meters) {
    return Number((meters / unit.meters).toPrecision(6)) + " " + unit.name
  }

  function summary() {
    var text = "Shape: " + root.shape
      + (backend.needsFile ? ", " + backend.fileName : "")
    for (var i = 0; i < dimensionFields.count; ++i) {
      var field = dimensionFields.itemAt(i)
      text += "\n" + field.label + ": " + lengthText(field.meters)
    }
    return text + "\nMaterial: " + materialBox.currentText + ", " + gradeBox.currentText
      + "\nMass: " + massText
      + (precious ? "\nPure metal: " + massWithUnit(result.pureMass) : "")
      + (result.cost !== undefined ? "\nCost: " + costText : "")
      + "\nVolume: " + volumeText
      + "\nSurface area: " + areaText
  }

  width: 1200
  height: 760
  minimumWidth: 960
  minimumHeight: 600
  title: "HexaMetric"
  color: "#1B1E23"
  font.pixelSize: 15

  palette.window: "#262B32"
  palette.windowText: "#E8ECF0"
  palette.base: "#1B1E23"
  palette.text: "#E8ECF0"
  palette.button: "#343B45"
  palette.buttonText: "#E8ECF0"
  palette.highlight: "#3D7EBF"
  palette.highlightedText: "#FFFFFF"

  Component.onCompleted: console.log("Ready, mass:", massText)

  header: Rectangle {
    height: 56
    color: "#262B32"

    Label {
      anchors.left: parent.left
      anchors.leftMargin: 20
      anchors.verticalCenter: parent.verticalCenter
      text: "HexaMetric"
      font.pixelSize: 20
      font.bold: true
    }

    Row {
      anchors.right: parent.right
      anchors.rightMargin: 20
      anchors.verticalCenter: parent.verticalCenter
      spacing: 10

      Label {
        anchors.verticalCenter: parent.verticalCenter
        text: "Units"
      }

      ComboBox {
        id: unitBox
        width: 90
        height: 32
        model: root.units.map(function (unit) { return unit.name })
        Accessible.name: "Units"
      }

      Button {
        width: 120
        height: 32
        text: "Open file…"
        onClicked: backend.chooseFile()
      }

      Button {
        id: copyButton
        width: 120
        height: 32
        opacity: enabled ? 1 : 0.4
        text: copiedTimer.running ? "Copied" : "Copy results"
        enabled: root.result.mass !== undefined
        onClicked: {
          backend.copyToClipboard(root.summary())
          copiedTimer.restart()
        }

        Timer {
          id: copiedTimer
          interval: 1500
        }
      }
    }
  }

  // Inputs
  Rectangle {
    id: inputs
    anchors.left: parent.left
    anchors.top: parent.top
    anchors.bottom: parent.bottom
    anchors.margins: 12
    width: 300
    radius: 6
    color: "#262B32"

    clip: true

    Flickable {
      id: inputsScroll
      anchors.fill: parent
      contentHeight: inputsColumn.height + 40
      boundsBehavior: Flickable.StopAtBounds
      interactive: contentHeight > height
      ScrollBar.vertical: ScrollBar {}

      Column {
        id: inputsColumn
        x: 20
        y: 20
        width: parent.width - 40
        spacing: 10

        SectionLabel { text: "Shape" }

        ComboBox {
          id: shapeBox
          width: parent.width
          height: 32
          model: backend.shapes
          Accessible.name: "Shape"
          currentIndex: backend.shapeIndex
          onActivated: backend.shapeIndex = index
        }

        Item { width: 1; height: 8 }

        SectionLabel {
          visible: backend.needsFile
          text: "File"
        }

        Button {
          width: parent.width
          height: 32
          visible: backend.needsFile
          text: fileMetrics.elidedText || "Choose file…"
          onClicked: backend.chooseFile()

          TextMetrics {
            id: fileMetrics
            text: backend.fileName
            elide: Text.ElideMiddle
            elideWidth: inputs.width - 70
          }
        }

        Item {
          width: parent.width
          height: 32
          visible: backend.needsFile

          Label {
            anchors.verticalCenter: parent.verticalCenter
            text: "Unit in the file"
          }

          ComboBox {
            anchors.right: parent.right
            width: 90
            height: 32
            model: root.units.map(function (unit) { return unit.name })
            Accessible.name: "Unit in the file"
            onActivated: backend.setFileUnit(root.units[index].meters)
          }
        }

        Label {
          width: parent.width
          visible: backend.needsFile
          text: backend.dimensions.length === 0
                ? "STL files don't store their unit, so check the size."
                : "Only used if the drawing doesn't store its unit."
          color: "#A9B4C0"
          font.pixelSize: 12
          wrapMode: Text.WordWrap
        }

        Item { width: 1; height: 8; visible: backend.needsFile && backend.dimensions.length > 0 }

        SectionLabel {
          visible: backend.dimensions.length > 0
          text: "Dimensions"
        }

        Repeater {
          id: dimensionFields
          model: backend.dimensions

          DimensionField {
            label: modelData.name
            unit: root.unit.name
            metersPerUnit: root.unit.meters
            meters: modelData.meters
            onEdited: backend.setDimension(index, meters)
          }
        }

        Label {
          width: parent.width
          // Fields already show their own message if a value isn't above 0
          visible: root.result.error !== undefined && !root.result.error.endsWith("above 0")
                   && (!backend.needsFile || backend.fileName !== "")
          text: root.result.error || ""
          color: "#FF9B8A"
          font.pixelSize: 12
          wrapMode: Text.WordWrap
        }

        Item { width: 1; height: 8 }

        SectionLabel { text: "Material" }

        ComboBox {
          id: materialBox
          width: parent.width
          height: 32
          model: backend.materials
          Accessible.name: "Material"
          currentIndex: backend.materialIndex
          onActivated: backend.materialIndex = index
        }

        Label { text: "Grade" }

        ComboBox {
          id: gradeBox
          width: parent.width
          height: 32
          model: backend.grades
          Accessible.name: "Grade"
          currentIndex: backend.gradeIndex
          onActivated: backend.gradeIndex = index
        }
      }
    }
  }

  // Drawing
  PartView {
    id: partView
    anchors.left: inputs.right
    anchors.right: results.left
    anchors.top: parent.top
    anchors.bottom: parent.bottom
    anchors.margins: 12
    mesh: backend.mesh
    valid: root.result.mass !== undefined
    color: root.materialColor(materialBox.currentText, gradeBox.currentText)
    sizeText: root.result.size === undefined ? "" : root.result.size.map(function (side) {
      return Number((side / root.unit.meters).toPrecision(4))
    }).join(" × ") + " " + root.unit.name
    message: {
      if (backend.needsFile && backend.fileName === "") {
        return "Choose a file to see the part"
      }
      return backend.needsFile ? "This part can't be calculated"
                               : "Enter valid dimensions to see the part"
    }

    Connections {
      target: backend
      function onShapeChanged() { partView.resetView() }
      function onFileChanged() { partView.resetView() }
    }
  }

  // Results
  Rectangle {
    id: results
    anchors.right: parent.right
    anchors.top: parent.top
    anchors.bottom: parent.bottom
    anchors.margins: 12
    width: 310
    radius: 6
    color: "#262B32"

    clip: true

    Flickable {
      id: resultsScroll
      anchors.fill: parent
      contentHeight: resultsColumn.height + 40
      boundsBehavior: Flickable.StopAtBounds
      interactive: contentHeight > height
      ScrollBar.vertical: ScrollBar {}

      Column {
        id: resultsColumn
        x: 20
        y: 20
        width: parent.width - 40
        spacing: 6

        SectionLabel { text: "Mass" }

        Label {
          width: parent.width
          text: root.massText
          font.pixelSize: 36
          font.bold: true
          fontSizeMode: Text.HorizontalFit
          minimumPixelSize: 18
        }

        ResultRow { label: "Volume"; value: root.volumeText }
        ResultRow { label: "Surface area"; value: root.areaText }
        ResultRow {
          visible: !backend.needsFile
          label: "Mass per meter"
          value: root.format(root.result.massPerLength, "kg/m")
        }

        Item { width: 1; height: 12 }

        SectionLabel { text: "Cost" }

        Label {
          width: parent.width
          text: root.costText
          font.pixelSize: 24
          font.bold: true
          fontSizeMode: Text.HorizontalFit
          minimumPixelSize: 14
        }

        ResultRow {
          visible: root.precious
          label: "Pure metal"
          value: root.massWithUnit(root.result.pureMass)
        }

        Label {
          text: root.precious ? "Price of pure " + materialBox.currentText.toLowerCase()
                              : "Price of the material"
          color: "#A9B4C0"
        }

        Row {
          width: parent.width
          spacing: 6

          TextField {
            id: priceField

            function showPrice() {
              text = backend.price > 0 ? String(Number(backend.price.toPrecision(8))) : ""
            }

            width: parent.width - 80 - 72 - 12
            height: 32
            horizontalAlignment: TextInput.AlignRight
            verticalAlignment: TextInput.AlignVCenter
            selectByMouse: true
            placeholderText: "Enter"
            color: text.trim() === "" || Number(text) > 0 ? "#E8ECF0" : "#FF9B8A"
            Accessible.name: "Price"
            onTextEdited: backend.setPrice(text.trim() === "" ? 0 : Number(text))
            Component.onCompleted: showPrice()

            Connections {
              target: backend
              function onPriceChanged() { priceField.showPrice() }
            }
          }

          ComboBox {
            width: 80
            height: 32
            model: ["EUR", "USD", "GBP", "CHF"]
            currentIndex: model.indexOf(backend.currency)
            Accessible.name: "Currency"
            onActivated: backend.currency = model[index]
          }

          ComboBox {
            readonly property var units: ["g", "ozt", "kg"]
            width: 72
            height: 32
            model: ["/ g", "/ ozt", "/ kg"]
            currentIndex: units.indexOf(backend.priceUnit)
            Accessible.name: "Price unit"
            onActivated: backend.priceUnit = units[index]
          }
        }

        Item { width: 1; height: 12 }

        SectionLabel {
          visible: root.shape !== "STL file"
          text: (root.shape === "DXF file" ? "Thickness" : "Length") + " for a mass"
        }

        Item {
          width: parent.width
          height: 32
          visible: root.shape !== "STL file"

          TextField {
            id: targetMass
            width: 110
            height: 32
            horizontalAlignment: TextInput.AlignRight
            verticalAlignment: TextInput.AlignVCenter
            selectByMouse: true
            Accessible.name: "Target mass"
          }

          Label {
            anchors.left: targetMass.right
            anchors.leftMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            text: root.precious ? "g" : "kg"
            color: "#A9B4C0"
          }

          Label {
            readonly property real mass: targetMass.text.trim() === ""
              ? NaN : Number(targetMass.text) * (root.precious ? 0.001 : 1)

            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            text: isFinite(mass) && mass > 0 && root.result.massPerLength !== undefined
                  ? root.lengthText(mass / root.result.massPerLength) : "–"
          }
        }

        Item { width: 1; height: 12 }

        SectionLabel { text: "Material properties" }

        ResultRow {
          label: "Density"
          value: root.plain(root.result.density, "kg/m³")
        }
        ResultRow {
          label: "Melting starts at"
          value: root.plain(root.result.meltingPoint === undefined
                            ? undefined : Math.round(root.result.meltingPoint - 273.15), "°C")
        }
        ResultRow {
          label: "Poisson's ratio"
          value: root.plain(root.result.poissonsRatio)
        }
        ResultRow {
          label: "Elastic modulus"
          value: root.plain(root.scaled(root.result.elasticModulus, 1e9), "GPa")
        }
        ResultRow {
          label: "Thermal conductivity"
          value: root.plain(root.result.thermalConductivity, "W/(m·K)")
        }

        Label {
          width: parent.width
          text: "Typical values. <a href=\"" + root.result.source.split(" ")[0] + "\">Source</a>"
          textFormat: Text.StyledText
          color: "#A9B4C0"
          linkColor: "#7FB2E5"
          font.pixelSize: 12
          onLinkActivated: Qt.openUrlExternally(link)
        }
      }
    }
  }
}
