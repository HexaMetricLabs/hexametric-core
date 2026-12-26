import QtQuick 2.15
import HexaMetric.Style 1.0 as Hx

/**
* Section that can be collapsed, and stays so after a restart
*/
Hx.Section {
  // Names the setting
  property string name

  collapsible: true
  Component.onCompleted: expanded = String(backend.uiSetting("expanded" + name, true)) === "true"
  onToggled: {
    expanded = !expanded
    backend.setUiSetting("expanded" + name, expanded)
  }
}
