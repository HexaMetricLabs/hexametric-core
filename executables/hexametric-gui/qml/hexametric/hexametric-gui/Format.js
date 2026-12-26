.pragma library

// Results use the larger unit that belongs to the selected length unit
var lengthUnits = [
  {name: "mm", meters: 0.001, big: "cm", bigMeters: 0.01},
  {name: "cm", meters: 0.01, big: "cm", bigMeters: 0.01},
  {name: "m", meters: 1, big: "m", bigMeters: 1},
  {name: "in", meters: 0.0254, big: "in", bigMeters: 0.0254}
]

/**
 * Five significant digits, but never fewer than the digits before the point.
 * Returns an empty text if the value isn't known.
 */
function number(value, grouped) {
  if (value === undefined || !isFinite(value)) {
    return ""
  }
  if (value === 0) {
    return "0"
  }
  var exponent = Math.floor(Math.log(Math.abs(value)) / Math.LN10 + 1e-12)
  if (exponent < -3 || exponent > 8) {
    return value.toExponential(4)
  }
  var decimals = Math.max(0, 4 - exponent)
  return grouped === false ? value.toFixed(decimals)
                           : value.toLocaleString(Qt.locale("en_US"), "f", decimals)
}

/** Published values without added zeros */
function plain(value) {
  return value === undefined ? "" : String(Number(value.toPrecision(6)))
}

function money(value, grouped) {
  if (value === undefined) {
    return ""
  }
  return grouped === false ? value.toFixed(2) : value.toLocaleString(Qt.locale("en_US"), "f", 2)
}

/** Unit for a mass in kg. Light parts are shown in grams. */
function massUnit(kilograms) {
  return kilograms < 1 ? {name: "g", kilograms: 0.001} : {name: "kg", kilograms: 1}
}

function scaled(value, factor) {
  return value === undefined ? undefined : value / factor
}

/** Web addresses as links that show the site */
function links(source) {
  return source.split(" ").map(function (address) {
    var site = address.replace(/^https?:\/\/(www\.)?/, "").split("/")[0]
    return "<a href=\"" + address + "\">" + site + "</a>"
  }).join(", ")
}
