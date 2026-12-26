import QtQuick 2.15
import HexaMetric.Style 1.0 as Hx
import "Format.js" as Format
import "MaterialLook.js" as MaterialLook

/**
* Selection of the geometry and the material
*/
Rectangle {
  id: root

  // Entry of Format.lengthUnits
  property var unit

  readonly property bool fileLoaded: backend.fileInfo.format !== undefined
  readonly property bool hasMaterial: backend.materialIndex >= 0

  signal materialRequested()

  function selectShape() {
    shapeBox.forceActiveFocus()
    shapeBox.popup.open()
  }

  color: Hx.Theme.surface

  Hx.ScrollPane {
    anchors.fill: parent

    Hx.Section {
      first: true
      title: "Geometry"

      Hx.FormRow {
        label: "Shape"

        Hx.ComboBox {
          id: shapeBox
          width: parent.width
          model: backend.shapes
          icons: backend.shapes.map(function (name) { return "shape-" + name.toLowerCase().replace(/ /g, "-") })
          selectedIndex: backend.shapeIndex
          placeholder: "Select geometry"
          Accessible.name: "Shape"
          onActivated: backend.shapeIndex = index
        }
      }

      Hx.Button {
        width: parent.width
        visible: backend.needsFile && !backend.fileName
        variant: "outlined"
        iconName: "import"
        text: "Import file…"
        toolTip: "Import an STL model or a DXF drawing"
        shortcut: "Ctrl+O"
        onClicked: backend.chooseFile()
      }

      SelectionCard {
        visible: backend.needsFile && backend.fileName !== ""
        title: backend.fileName
        titleElide: Text.ElideMiddle
        detail: root.fileLoaded ? backend.fileInfo.format + " · " + Format.fileContent(backend.fileInfo)
                                : backend.geometryState === "loading" ? "Loading…" : "Can't be used"
        error: backend.fileError !== ""
        action: "Replace"
        actionToolTip: "Choose another file"
        toolTip: backend.filePath
        onActionTriggered: backend.chooseFile()

        Hx.Icon {
          anchors.centerIn: parent
          width: 22
          name: backend.fileError ? "error" : backend.fileInfo.format === "STL" ? "cube" : "file"
          color: backend.fileError ? Hx.Theme.error : Hx.Theme.primary
        }
      }

      Hx.Message {
        error: true
        text: backend.fileError
      }

      Hx.FormRow {
        visible: root.fileLoaded
        label: "File unit"

        Hx.ComboBox {
          width: parent.width
          visible: !backend.fileHasUnit
          model: Format.lengthUnits.map(function (unit) { return unit.name })
          selectedIndex: model.indexOf(Format.unitName(backend.fileUnit))
          Accessible.name: "Unit of the file"
          onActivated: backend.setFileUnit(Format.lengthUnits[index].meters)
        }

        Text {
          height: Hx.Theme.controlHeight
          visible: backend.fileHasUnit
          verticalAlignment: Text.AlignVCenter
          text: Format.unitName(backend.fileUnit) + ", set by the file"
          color: Hx.Theme.text
          font.pixelSize: Hx.Theme.fontBody
        }
      }

      Hx.Message {
        visible: root.fileLoaded && !backend.fileHasUnit
        text: "This file doesn't store its unit. Compare the size in the view with the real part."
      }
    }

    Hx.Section {
      visible: backend.dimensions.length > 0
      title: "Dimensions"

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
    }

    Hx.Section {
      title: "Material"

      Hx.Button {
        width: parent.width
        visible: !root.hasMaterial
        variant: "outlined"
        iconName: "layers"
        text: "Select material"
        toolTip: "Search all materials and grades"
        shortcut: "Ctrl+M"
        onClicked: root.materialRequested()
      }

      SelectionCard {
        visible: root.hasMaterial
        title: backend.materials[backend.materialIndex] || ""
        detail: {
          if (backend.material.density === undefined) {
            return backend.customMaterial ? "Enter the density" : "Select a grade"
          }
          return (backend.material.grade ? backend.material.grade + " · " : "")
              + Format.grouped(backend.material.density) + " kg/m³"
        }
        action: "Change"
        actionToolTip: "Search all materials and grades"
        actionShortcut: "Ctrl+M"
        onActionTriggered: root.materialRequested()

        Hx.Swatch {
          anchors.fill: parent
          radius: Hx.Theme.radius
          color: MaterialLook.look(backend.materials[backend.materialIndex], backend.material.grade).color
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
        enabled: root.hasMaterial

        Hx.ComboBox {
          width: parent.width
          model: backend.grades
          selectedIndex: backend.gradeIndex
          placeholder: "Select grade"
          Accessible.name: "Grade"
          onActivated: backend.gradeIndex = index
        }
      }
    }
  }
}
