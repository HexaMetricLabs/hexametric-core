import QtQuick 2.15
import HexaMetric.Style 1.0 as Hx
import "Format.js" as Format

/**
* Selection of the geometry and the material
*/
Rectangle {
  id: root

  // Entry of Format.lengthUnits
  property var unit

  readonly property bool isStl: backend.shapes[backend.shapeIndex] === "STL file"

  function unitIndexOf(meters) {
    return Format.lengthUnits.findIndex(function (unit) {
      return Math.abs(unit.meters - meters) < 1e-9 * meters
    })
  }

  color: Hx.Theme.surface

  Hx.ScrollPane {
    anchors.fill: parent

    Hx.SectionHeader {
      first: true
      text: "Geometry"
    }

    Hx.FormRow {
      label: "Shape"

      Hx.ComboBox {
        width: parent.width
        model: backend.shapes
        selectedIndex: backend.shapeIndex
        placeholder: "Select a shape"
        Accessible.name: "Shape"
        onActivated: backend.shapeIndex = index
      }
    }

    Hx.FormRow {
      visible: backend.needsFile
      label: "File"

      Hx.Button {
        width: parent.width
        iconName: backend.fileName ? "file" : "open"
        text: backend.fileName || "Choose file…"
        elide: Text.ElideMiddle
        alignment: Qt.AlignLeft
        toolTip: backend.filePath ? backend.filePath + "\nClick to choose another file" : "Choose an STL or DXF file"
        onClicked: backend.chooseFile()
      }
    }

    Hx.FormRow {
      visible: backend.needsFile && backend.fileName !== "" && backend.fileError === ""
      label: "File unit"

      Hx.ComboBox {
        width: parent.width
        visible: !backend.fileHasUnit
        model: Format.lengthUnits.map(function (unit) { return unit.name })
        selectedIndex: root.unitIndexOf(backend.fileUnit)
        Accessible.name: "Unit of the file"
        onActivated: backend.setFileUnit(Format.lengthUnits[index].meters)
      }

      Text {
        readonly property int unitIndex: root.unitIndexOf(backend.fileUnit)

        height: Hx.Theme.controlHeight
        visible: backend.fileHasUnit
        verticalAlignment: Text.AlignVCenter
        text: (unitIndex >= 0 ? Format.lengthUnits[unitIndex].name : Format.plain(backend.fileUnit) + " m")
              + ", set by the file"
        color: Hx.Theme.text
        font.pixelSize: Hx.Theme.fontBody
      }
    }

    Hx.Message {
      visible: backend.needsFile && backend.fileName !== "" && backend.fileError === "" && !backend.fileHasUnit
      text: "This file doesn't store its unit. Compare the size in the view with the real part."
    }

    Hx.Message {
      error: true
      text: backend.fileError
    }

    Hx.SectionHeader {
      visible: backend.dimensions.length > 0
      text: "Dimensions"
    }

    Repeater {
      model: backend.dimensions

      Hx.FormRow {
        label: modelData.name

        Hx.NumberInput {
          name: modelData.name
          suffix: root.unit.name
          factor: root.unit.meters
          example: modelData.example
          Component.onCompleted: setValue(modelData.meters)
          // Tell a missing value (NaN) from an invalid one (0)
          onEdited: backend.setDimension(index, invalid ? 0 : value)
        }
      }
    }

    Hx.Message {
      error: true
      text: backend.dimensionError ? backend.dimensionError + "." : ""
    }

    Hx.SectionHeader { text: "Material" }

    Hx.FormRow {
      label: "Search"

      Hx.SearchInput {
        id: searchInput
        width: parent.width
        placeholderText: "e.g. PLA or 1.4301"
        Accessible.name: "Search for a material"
        onSearched: results = backend.searchMaterials(text)
        onSelected: {
          backend.materialIndex = entry.materialIndex
          backend.gradeIndex = entry.gradeIndex
        }

        Connections {
          target: backend
          function onWasReset() { searchInput.clear() }
        }
      }
    }

    Hx.FormRow {
      label: "Material"

      Hx.ComboBox {
        width: parent.width
        model: backend.materials
        selectedIndex: backend.materialIndex
        placeholder: "Select a material"
        Accessible.name: "Material"
        onActivated: backend.materialIndex = index
      }
    }

    Hx.FormRow {
      visible: backend.customMaterial
      label: "Density"

      Hx.NumberInput {
        id: densityInput
        name: "Density"
        suffix: "kg/m³"
        example: 1200
        Component.onCompleted: setValue(backend.density)
        onEdited: backend.setDensity(value)

        Connections {
          target: backend
          function onWasReset() { densityInput.setValue(NaN) }
        }
      }
    }

    Hx.FormRow {
      visible: !backend.customMaterial
      label: "Grade"
      enabled: backend.materialIndex >= 0

      Hx.ComboBox {
        width: parent.width
        model: backend.grades
        selectedIndex: backend.gradeIndex
        placeholder: "Select a grade"
        Accessible.name: "Grade"
        onActivated: backend.gradeIndex = index
      }
    }
  }
}
