import QtQuick 2.15
import QtQuick.Templates 2.15 as T
import HexaMetric.Style 1.0 as Hx
import "Format.js" as Format
import "MaterialLook.js" as MaterialLook

/**
* Search and selection of a material grade. Nothing changes until the user picks
* a grade.
*/
Hx.Dialog {
  id: root

  // Index of the family that is shown, -1 for all
  property int family: -1

  readonly property bool searching: search.text.trim() !== ""
  readonly property var entries: !visible ? []
                                          : searching ? backend.searchMaterials(search.text) : backend.listMaterials(family)

  function choose(entry) {
    if (entry) {
      backend.materialIndex = entry.materialIndex
      backend.gradeIndex = entry.gradeIndex
      close()
    }
  }

  title: "Select material"
  width: Math.min(720, parent ? parent.width - 48 : 720)
  height: Math.min(560, parent ? parent.height - 48 : 560)

  onAboutToShow: {
    search.clear()
    family = backend.customMaterial ? -1 : backend.materialIndex
  }
  onOpened: {
    search.forceActiveFocus()
    var selected = entries.findIndex(function (entry) {
      return entry.materialIndex === backend.materialIndex && entry.gradeIndex === backend.gradeIndex
    })
    grades.currentIndex = Math.max(0, selected)
    grades.positionViewAtIndex(grades.currentIndex, ListView.Contain)
    families.positionViewAtIndex(families.currentIndex, ListView.Contain)
  }

  contentItem: Item {
    Hx.SearchInput {
      id: search
      width: parent.width
      placeholderText: "Search by name, grade or number, such as PLA, 6061 or 1.4301"
      Accessible.name: "Search for a material"
      Keys.onDownPressed: grades.incrementCurrentIndex()
      Keys.onUpPressed: grades.decrementCurrentIndex()
      Keys.onReturnPressed: root.choose(root.entries[grades.currentIndex])
      Keys.onEnterPressed: root.choose(root.entries[grades.currentIndex])
    }

    ListView {
      id: families
      anchors.top: search.bottom
      anchors.topMargin: Hx.Theme.spacingMedium
      anchors.bottom: footer.top
      anchors.bottomMargin: Hx.Theme.spacing
      width: 190
      clip: true
      boundsBehavior: Flickable.StopAtBounds
      highlightMoveDuration: 0
      activeFocusOnTab: true
      Accessible.role: Accessible.List
      Accessible.name: "Material families"
      // The last entry of backend.materials is the custom density
      model: ["All materials"].concat(backend.materials.slice(0, -1))
      currentIndex: root.family + 1
      Keys.onDownPressed: root.family = Math.min(root.family + 1, count - 2)
      Keys.onUpPressed: root.family = Math.max(root.family - 1, -1)

      T.ScrollBar.vertical: Hx.ScrollIndicator {}

      delegate: MaterialRow {
        width: families.width - 10
        selected: index === root.family + 1 && !root.searching
        focused: selected && families.activeFocus
        title: modelData
        swatch: index > 0 ? MaterialLook.look(modelData).color : "transparent"
        onClicked: {
          search.clear()
          root.family = index - 1
        }
      }
    }

    Rectangle {
      anchors.top: families.top
      anchors.bottom: families.bottom
      x: families.width + Hx.Theme.spacingSmall
      width: 1
      color: Hx.Theme.outlineVariant
    }

    ListView {
      id: grades
      anchors.top: families.top
      anchors.bottom: families.bottom
      anchors.left: families.right
      anchors.leftMargin: Hx.Theme.spacingMedium
      anchors.right: parent.right
      clip: true
      boundsBehavior: Flickable.StopAtBounds
      highlightMoveDuration: 0
      activeFocusOnTab: true
      Accessible.role: Accessible.List
      Accessible.name: "Grades"
      model: root.entries
      onModelChanged: currentIndex = count > 0 ? 0 : -1
      Keys.onReturnPressed: root.choose(root.entries[currentIndex])
      Keys.onEnterPressed: root.choose(root.entries[currentIndex])

      T.ScrollBar.vertical: Hx.ScrollIndicator {}

      delegate: MaterialRow {
        width: grades.width - 10
        selected: modelData.materialIndex === backend.materialIndex && modelData.gradeIndex === backend.gradeIndex
        focused: ListView.isCurrentItem && (search.activeFocus || grades.activeFocus)
        title: modelData.grade
        detail: (root.searching || root.family < 0 ? [modelData.family] : [])
          .concat(modelData.aliases || []).join(" · ")
        value: Format.grouped(modelData.density) + " kg/m³"
        swatch: MaterialLook.look(modelData.family, modelData.grade).color
        onClicked: root.choose(modelData)
      }
    }

    Column {
      anchors.centerIn: grades
      width: grades.width - 2 * Hx.Theme.spacingSection
      visible: root.searching && grades.count === 0
      spacing: Hx.Theme.spacingSmall

      Text {
        width: parent.width
        horizontalAlignment: Text.AlignHCenter
        text: "Nothing found"
        color: Hx.Theme.text
        font.pixelSize: Hx.Theme.fontTitle
        font.weight: Font.Medium
      }

      Text {
        width: parent.width
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
        text: "Try another name, or enter the density yourself."
        color: Hx.Theme.textSecondary
        font.pixelSize: Hx.Theme.fontBody
      }
    }

    Item {
      id: footer
      anchors.bottom: parent.bottom
      width: parent.width
      height: Hx.Theme.controlHeight

      Text {
        anchors.verticalCenter: parent.verticalCenter
        visible: grades.count > 0
        text: Format.count(grades.count, "grade")
        color: Hx.Theme.textMuted
        font.pixelSize: Hx.Theme.fontSmall
      }

      Hx.Button {
        anchors.right: parent.right
        variant: "outlined"
        text: "Use a custom density"
        toolTip: "For materials that aren't in the list"
        onClicked: {
          backend.materialIndex = backend.materials.length - 1
          root.close()
        }
      }
    }
  }
}
