pragma Singleton
import QtQuick 2.15

/**
* Colors, sizes and fonts of all HexaMetric applications
*/
QtObject {
  // Surfaces, from back to front
  readonly property color canvas: "#14171B"
  readonly property color surface: "#1D2126"
  readonly property color control: "#2A3038"
  readonly property color controlHover: "#353C46"
  readonly property color controlPressed: "#22272E"
  readonly property color field: "#14171B"

  // Lines
  readonly property color separator: "#323942"
  readonly property color controlBorder: "#6A7785"
  readonly property color controlBorderHover: "#7E8B99"

  // Text
  readonly property color text: "#E6E9ED"
  readonly property color textSecondary: "#A9B2BD"
  readonly property color textMuted: "#929DAA"
  readonly property color textDisabled: "#66717D"
  readonly property color textOnAccent: "#FFFFFF"

  // Accents, only for the focus, the selection and links
  readonly property color accent: "#5B9FE3"
  readonly property color accentFill: "#2B6CB0"
  readonly property color error: "#F28B82"

  // Fonts
  readonly property int fontSmall: 11
  readonly property int fontBody: 13
  readonly property int fontTitle: 15
  readonly property int fontResult: 18
  readonly property int fontHero: 30

  // Spacing
  readonly property int spacingSmall: 4
  readonly property int spacing: 8
  readonly property int spacingLarge: 16
  readonly property int spacingSection: 24

  // Controls
  readonly property int radius: 3
  readonly property int controlHeight: 28
  readonly property int iconSize: 16
  readonly property int toolTipDelay: 600
}
