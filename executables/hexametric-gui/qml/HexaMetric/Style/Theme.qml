pragma Singleton
import QtQuick 2.15

/**
* Design tokens of all HexaMetric applications: colors, type, sizes and motion
*
* The color roles follow Material Design 3. Surfaces that are closer to the user
* are lighter in the dark theme, so only floating ones need a shadow.
*/
QtObject {
  // Set by the application
  property bool dark: true

  // Surfaces, from back to front
  readonly property color background: dark ? "#14171B" : "#E9ECF1"
  readonly property color surface: dark ? "#1A1D23" : "#FAFBFD"
  readonly property color surfaceContainer: dark ? "#20242B" : "#EFF2F6"
  readonly property color surfaceFloating: dark ? "#282D35" : "#FFFFFF"
  readonly property color surfaceElevated: dark ? "#30353D" : "#E2E6EC"
  readonly property color inverseSurface: dark ? "#E2E6ED" : "#2E3238"
  // Border that keeps a swatch visible on every surface
  readonly property color swatchOutline: dark ? "#33FFFFFF" : "#33000000"
  readonly property color scrim: dark ? "#99000000" : "#66000000"
  readonly property color shadow: dark ? "#30000000" : "#16101828"

  // Main actions, the selection and the focus
  readonly property color primary: dark ? "#A8C7FA" : "#2F5D92"
  readonly property color textOnPrimary: dark ? "#0F2F55" : "#FFFFFF"
  readonly property color primaryContainer: dark ? "#384C69" : "#D3E3F8"
  readonly property color textOnPrimaryContainer: dark ? "#D5E3FA" : "#17375E"

  // States
  readonly property color error: dark ? "#FFB4AB" : "#B3261E"
  readonly property color success: dark ? "#8FD6A4" : "#23693B"

  // Text
  readonly property color text: dark ? "#E2E6ED" : "#1A1D22"
  readonly property color textSecondary: dark ? "#A5ADBA" : "#4A515C"
  readonly property color textMuted: dark ? "#929BA9" : "#5B6370"
  readonly property color textDisabled: dark ? "#626B78" : "#9AA1AC"
  readonly property color textOnInverse: dark ? "#1A1D23" : "#F2F4F8"

  // Lines. Controls need the stronger one to be recognized.
  readonly property color outline: dark ? "#727C8B" : "#737B88"
  readonly property color outlineVariant: dark ? "#343B46" : "#D3D8E0"

  // Ground below the part
  readonly property color grid: dark ? "#4A5361" : "#B4BCC8"

  // Axes of the part
  readonly property var axes: dark ? ["#EC8078", "#86C776", "#79ADEB"] : ["#B93A32", "#2F7D32", "#2B66B1"]

  // How strong a control changes below the mouse
  readonly property real hoverOpacity: 0.08
  readonly property real pressedOpacity: 0.14

  // Type scale in pixels
  readonly property int fontSmall: 12
  readonly property int fontBody: 13
  readonly property int fontTitle: 14
  readonly property int fontBrand: 16
  readonly property int fontHeadline: 18
  readonly property int fontDisplay: 34

  // Spacing
  readonly property int spacingSmall: 4
  readonly property int spacing: 8
  readonly property int spacingMedium: 12
  readonly property int spacingLarge: 16
  readonly property int spacingSection: 24

  // Shape
  readonly property int radiusSmall: 4
  readonly property int radius: 6
  readonly property int radiusLarge: 10

  // Controls
  readonly property int controlHeight: 32
  readonly property int controlHeightSmall: 28
  readonly property int controlPadding: 10
  readonly property int rowHeight: 32
  readonly property int labelWidth: 96
  readonly property int iconSize: 18
  readonly property int iconSizeLarge: 44

  // Motion in ms
  readonly property int durationShort: 120
  readonly property int durationMedium: 180
  readonly property int toolTipDelay: 600

  // Used until the window has the new design
  readonly property color canvas: "#14171B"
  readonly property color control: "#2A3038"
  readonly property color controlHover: "#353C46"
  readonly property color controlPressed: "#22272E"
  readonly property color field: "#14171B"
  readonly property color separator: "#323942"
  readonly property color controlBorder: "#6A7785"
  readonly property color controlBorderHover: "#7E8B99"
  readonly property color textOnAccent: "#FFFFFF"
  readonly property color accent: "#5B9FE3"
  readonly property color accentFill: "#2B6CB0"
  readonly property int fontResult: 18
  readonly property int fontHero: 30
}
