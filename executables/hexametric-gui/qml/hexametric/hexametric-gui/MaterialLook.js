.pragma library

// Color, metalness and roughness of each material family in the 3D view
var families = {
  "Alloy copper": ["#C48058", 1, 0.38],
  "Alloy steel": ["#A3A9B0", 1, 0.42],
  "Aluminium": ["#CDD2D7", 1, 0.4],
  "Brass": ["#D3B25A", 1, 0.32],
  "Bronze": ["#B78A50", 1, 0.38],
  "Cast iron": ["#7C8188", 0.8, 0.65],
  "Concrete": ["#A9A69F", 0, 0.95],
  "Copper": ["#D0805A", 1, 0.3],
  "Glass and ceramic": ["#BFD3D6", 0, 0.12],
  "Gold": ["#E3B94C", 1, 0.25],
  "Laminate": ["#8A9A5B", 0, 0.5],
  "Magnesium": ["#BDC0C2", 1, 0.5],
  "Nickel": ["#C2BDB0", 1, 0.32],
  "Palladium": ["#CBCDD0", 1, 0.28],
  "Plastic": ["#6E9BC4", 0, 0.45],
  "Platinum": ["#D4D5D6", 1, 0.25],
  "Reinforced plastic": ["#5F6B78", 0, 0.6],
  "Rubber": ["#4C5056", 0, 0.85],
  "Silver": ["#E0E2E4", 1, 0.2],
  "Stainless steel": ["#C0C5CA", 1, 0.3],
  "Steel": ["#AEB5BD", 1, 0.42],
  "Titanium": ["#A8A6A8", 1, 0.45],
  "Tool steel": ["#969CA4", 1, 0.38],
  "Wood": ["#BC9264", 0, 0.8],
  "Zinc": ["#B4BBC2", 1, 0.48]
}

/** Look of a material. Without one the part is neutral. */
function look(family, grade) {
  var values = families[family] || ["#A9B3BF", 0, 0.55]
  var color = values[0]
  if (family === "Gold" && grade) {
    color = grade.indexOf("White") >= 0 ? "#DAD7CD" : grade.indexOf("Rose") >= 0 ? "#DFA283" : color
  }
  return {color: color, metalness: values[1], roughness: values[2]}
}
