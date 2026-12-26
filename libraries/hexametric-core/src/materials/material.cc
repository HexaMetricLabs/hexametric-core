/**
 * @file material.cc
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Material data and lookup.
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
 * @license This project is released under the MIT license, see LICENSE.
 */
#include "hexametric/hexametric-core/materials/material.h" // for Material

#include <algorithm> // for std::find
#include <stdexcept> // for std::invalid_argument
#include <string>    // for std::string

#include "hexametric/hexametric-base/names.h" // for SameName

namespace hexametric::core::materials {
namespace {
struct Row {
  std::string_view family;
  std::string_view grade;
  double density;                      // kg/m^3
  std::optional<double> melting_point; // K
  std::optional<double> poissons_ratio;
  std::optional<double> thermal_conductivity; // W/(m*K)
  std::optional<double> elastic_modulus;      // GPa
  std::string_view source;
  std::optional<double> fineness = {};
};

// Typical values from the listed source, converted to SI units:
// - Where the source gives a range, this is the middle of the range.
// - For copper.org, Poisson's ratio is calculated from the listed modulus of
//   elasticity and modulus of rigidity, and left out if it is implausible.
// - 1751 Class 3 is taken as C17510, the RWMA class 3 copper.
// - Fineness is the nominal hallmark, not the slightly higher real content.
// clang-format off
const Row kRows[] = {
    // Alloy copper
    {"Alloy copper", "145 Tellurium", 8940, 1324, 0.33, 354.8, 117,
     "https://alloys.copper.org/alloy/C14500"},
    {"Alloy copper", "172 Beryllium", 8260, 1139, 0.27, 107.3, 128,
     "https://alloys.copper.org/alloy/C17200"},
    {"Alloy copper", "182 Class 2", 8890, 1343, {}, 323.6, 117,
     "https://alloys.copper.org/alloy/C18200"},
    {"Alloy copper", "194 Iron", 8910, 1355, 0.33, 259.6, 121,
     "https://alloys.copper.org/alloy/C19400"},
    {"Alloy copper", "195 Iron", 8913, 1358, {}, 199, 119,
     "https://alloys.copper.org/alloy/C19500"},
    {"Alloy copper", "655 Silicon", 8530, 1244, 0.34, 36.3, 103,
     "https://alloys.copper.org/alloy/C65500"},
    {"Alloy copper", "706 Nickel", 8940, 1372, 0.32, 45, 124,
     "https://alloys.copper.org/alloy/C70600"},
    {"Alloy copper", "715 Nickel", 8940, 1444, 0.33, 29.4, 152,
     "https://alloys.copper.org/alloy/C71500"},
    {"Alloy copper", "725 Nickel", 8890, 1333, 0.33, 53.7, 138,
     "https://alloys.copper.org/alloy/C72500"},
    {"Alloy copper", "735 Nickel Silver", 8800, 1364, 0.32, 36.3, 124,
     "https://alloys.copper.org/alloy/C73500"},
    {"Alloy copper", "752 Nickel Silver", 8750, 1344, 0.32, 32.9, 124,
     "https://alloys.copper.org/alloy/C75200"},
    {"Alloy copper", "762 Nickel Silver", 8580, 1255, 0.32, 45, 124,
     "https://alloys.copper.org/alloy/C76200"},
    {"Alloy copper", "770 Nickel Silver", 8700, {}, 0.32, 29.4, 124,
     "https://alloys.copper.org/alloy/C77000"},
    {"Alloy copper", "1751 Class 3", 8770, 1303, 0.28, 207.7, 132,
     "https://alloys.copper.org/alloy/C17510"},
    {"Alloy copper", "MoldMAX HH", 8360, 1143.15, {}, 130, 131,
     "https://hkvxni.files.cmp.optimizely.com/download/32ce92cebf7511eea897020d2527510b"},
    {"Alloy copper", "PROtherm", 8830, 1313.15, {}, 250, 138,
     "https://hkvxni.files.cmp.optimizely.com/download/3256c8e8bf7511eebce2520d6e7a9410"},
    // Alloy steel
    {"Alloy steel", "4135", 7850, {}, {}, {}, {},
     "https://alloysintl.com/inventory/alloy-steel/alloy-steel-4135/"},
    {"Alloy steel", "4140", 7850, 1689.15, 0.285, 42.6, 200,
     "https://www.azom.com/article.aspx?ArticleID=6769"},
    {"Alloy steel", "4340", 7850, 1700.15, 0.285, 44.5, 200,
     "https://www.azom.com/article.aspx?ArticleID=6772"},
    // Aluminium
    {"Aluminium", "1100", 2710, {}, 0.33, 218, 68.9,
     "https://www.azom.com/article.aspx?ArticleID=6588"
     " https://www.engineeringtoolbox.com/properties-aluminum-pipe-d_1340.html"},
    {"Aluminium", "2011", 2820, {}, 0.33, 152, {},
     "https://www.azom.com/article.aspx?ArticleID=6613"},
    {"Aluminium", "2014", 2800, 783.15, 0.33, 192, 73.1,
     "https://www.azom.com/article.aspx?ArticleID=6614"
     " https://www.engineeringtoolbox.com/properties-aluminum-pipe-d_1340.html"},
    {"Aluminium", "2024", 2780, {}, {}, {}, 73,
     "https://en.wikipedia.org/wiki/2024_aluminium_alloy"},
    {"Aluminium", "3003", 2730, 917.15, 0.33, 162, 68.9,
     "https://www.azom.com/article.aspx?ArticleID=6618"
     " https://www.engineeringtoolbox.com/properties-aluminum-pipe-d_1340.html"},
    {"Aluminium", "5052", 2680, {}, 0.33, 137, 70.3,
     "https://www.azom.com/article.aspx?ArticleID=6626"
     " https://www.engineeringtoolbox.com/properties-aluminum-pipe-d_1340.html"},
    {"Aluminium", "6061", 2700, 861.15, 0.33, 167, 68.9,
     "https://www.azom.com/article.aspx?ArticleID=6636"},
    {"Aluminium", "6063", 2700, 895.15, 0.33, 218, 68.9,
     "https://www.azom.com/article.aspx?ArticleID=6637"
     " https://www.engineeringtoolbox.com/properties-aluminum-pipe-d_1340.html"},
    {"Aluminium", "7075", 2810, 750.15, 0.33, 140, 71.7,
     "https://en.wikipedia.org/wiki/7075_aluminium_alloy"},
    // Brass
    {"Brass", "240 Low", 8670, 1239, 0.33, 140.2, 110,
     "https://alloys.copper.org/alloy/C24000"},
    {"Brass", "260 Cartridge", 8530, 1189, 0.33, 121.2, 110,
     "https://alloys.copper.org/alloy/C26000"},
    {"Brass", "353 Leaded", 8470, 1161, 0.34, 116, 103,
     "https://alloys.copper.org/alloy/C35300"},
    {"Brass", "360", 8500, 1161, 0.32, 116, 97,
     "https://alloys.copper.org/alloy/C36000"},
    {"Brass", "365", 8410, 1161, 0.34, 122.9, 103,
     "https://alloys.copper.org/alloy/C36500"},
    {"Brass", "385", 8470, 1150, 0.32, 122.9, 97,
     "https://alloys.copper.org/alloy/C38500"},
    {"Brass", "464", 8410, 1161, 0.34, 116, 103,
     "https://alloys.copper.org/alloy/C46400"},
    // Bronze
    {"Bronze", "AMPCO 18", 7450, {}, {}, 63, {},
     "https://www.ampcometal.com/documents/Technical-Datasheet-AMPCO-18-EN.pdf"},
    {"Bronze", "AMPCO 21", 7200, {}, {}, 42, {},
     "https://www.ampcometal.com/documents/Technical-Datasheet-AMPCO-21-EN.pdf"},
    {"Bronze", "314 Commercial", 8830, 1283, 0.33, 180, 117,
     "https://alloys.copper.org/alloy/C31400"},
    {"Bronze", "425 Ambronze", 8780, 1283, {}, 119.4, {},
     "https://alloys.copper.org/alloy/C42500"},
    {"Bronze", "485 Naval", 8440, 1161, 0.34, 116, 103,
     "https://alloys.copper.org/alloy/C48500"},
    {"Bronze", "510 Phosphor", 8860, 1228, 0.33, 69.2, 110,
     "https://alloys.copper.org/alloy/C51000"},
    {"Bronze", "524 Phosphor", 8780, 1116, 0.33, 50.2, 110,
     "https://alloys.copper.org/alloy/C52400"},
    {"Bronze", "532 Phosphor", 8940, {}, {}, {}, {},
     "https://alloys.copper.org/alloy/C53200"},
    {"Bronze", "534 Phosphor", 8910, 1228, 0.33, 69.2, 110,
     "https://alloys.copper.org/alloy/C53400"},
    {"Bronze", "544 Phosphor", 8890, 1200, 0.34, 86.5, 103,
     "https://alloys.copper.org/alloy/C54400"},
    {"Bronze", "613 Aluminium", 7950, 1314, 0.33, 55.4, 117,
     "https://alloys.copper.org/alloy/C61300"},
    {"Bronze", "614 Aluminium", 7890, 1314, 0.33, 67.5, 117,
     "https://alloys.copper.org/alloy/C61400"},
    {"Bronze", "623 Aluminium", 7670, 1314, 0.33, 53.7, 117,
     "https://alloys.copper.org/alloy/C62300"},
    {"Bronze", "624 Aluminium", 7450, 1300, 0.33, 58.8, 117,
     "https://alloys.copper.org/alloy/C62400"},
    {"Bronze", "625 Aluminium", 7210, 1320, {}, 46.7, 110,
     "https://alloys.copper.org/alloy/C62500"},
    {"Bronze", "630 Nickel Aluminium", 7580, 1308, 0.37, 39.1, 121,
     "https://alloys.copper.org/alloy/C63000"},
    {"Bronze", "642 Silicon Aluminium", 7690, 1255, 0.33, 45, 110,
     "https://alloys.copper.org/alloy/C64200"},
    {"Bronze", "932 Bearing", 8910, 1128, {}, 58.2, 100,
     "https://alloys.copper.org/alloy/C93200"},
    {"Bronze", "954 Aluminium", 7450, 1300, {}, 58.7, 107,
     "https://alloys.copper.org/alloy/C95400"},
    {"Bronze", "Oilite SAE 841", 6600, {}, {}, {}, {},
     "https://nationalbronze.com/sae-841-bronze-bearings.php"},
    // Copper
    {"Copper", "101", 8940, 1356, 0.33, 391.1, 117,
     "https://alloys.copper.org/alloy/C10100"},
    {"Copper", "102", 8940, 1356, 0.33, 391.1, 117,
     "https://alloys.copper.org/alloy/C10200"},
    {"Copper", "103", 8940, 1356, 0.33, 386, 117,
     "https://alloys.copper.org/alloy/C10300"},
    {"Copper", "110", 8910, 1338, 0.33, 391.1, 117,
     "https://alloys.copper.org/alloy/C11000"},
    {"Copper", "122", 8940, {}, 0.33, 339.2, 117,
     "https://alloys.copper.org/alloy/C12200"},
    // Gold
    {"Gold", "24k", 19300, 1337.55, 0.42, 318, 78.5,
     "https://www.azom.com/article.aspx?ArticleID=1965", 0.999},
    {"Gold", "22k Yellow", 17800, 1238.15, {}, {}, {},
     "https://www.cooksongold.com/downloads/files/bullion/22ctDS_properties_sheet.pdf", 0.916},
    {"Gold", "18k Yellow", 15500, 1178.15, {}, {}, {},
     "https://www.cooksongold.com/downloads/files/bullion/18ctHB_properties_sheet.pdf", 0.75},
    {"Gold", "18k Rose", 15300, 1158.15, {}, {}, {},
     "https://www.cooksongold.com/downloads/files/bullion/18ctRP_properties_sheet.pdf", 0.75},
    {"Gold", "18k White", 14800, 1203.15, {}, {}, {},
     "https://www.cooksongold.com/downloads/files/bullion/18ctWNC_properties_sheet.pdf", 0.75},
    {"Gold", "18k White Palladium", 16200, 1453.15, {}, {}, {},
     "https://www.cooksongold.com/downloads/files/bullion/18ctMW_properties_sheet.pdf", 0.75},
    {"Gold", "14k Yellow", 13000, 1103.15, {}, {}, {},
     "https://www.cooksongold.com/downloads/files/bullion/14ctAY_properties_sheet.pdf", 0.585},
    {"Gold", "14k White", 12900, 1253.15, {}, {}, {},
     "https://www.cooksongold.com/downloads/files/bullion/14ctAW_properties_sheet.pdf", 0.585},
    {"Gold", "9k Yellow", 11200, 1153.15, {}, {}, {},
     "https://www.cooksongold.com/downloads/files/bullion/9ctDF_properties_sheet.pdf", 0.375},
    {"Gold", "9k Rose", 11100, 1173.15, {}, {}, {},
     "https://www.cooksongold.com/downloads/files/bullion/9ctMR_properties_sheet.pdf", 0.375},
    {"Gold", "9k White", 11000, 1248.15, {}, {}, {},
     "https://www.cooksongold.com/downloads/files/bullion/9ctHW_properties_sheet.pdf", 0.375},
    // Magnesium
    {"Magnesium", "AZ31B", 1770, {}, 0.35, 96, 44.8,
     "https://www.azom.com/article.aspx?ArticleID=6707"},
    // Nickel
    {"Nickel", "201", 8890, 1708.15, {}, 79.3, {},
     "https://www.specialmetals.com/documents/technical-bulletins/nickel-200.pdf"},
    {"Nickel", "220", 8910, 1723.15, {}, 59, {},
     "https://www.azom.com/article.aspx?ArticleID=7705"},
    {"Nickel", "400", 8800, 1573.15, 0.32, 22, 179,
     "https://www.specialmetals.com/documents/technical-bulletins/monel-alloy-400.pdf"},
    // Palladium
    {"Palladium", "999", 12023, {}, 0.39, 72, 121,
     "https://winter.group.shef.ac.uk/webelements/palladium/physics.html", 0.999},
    {"Palladium", "950 Ruthenium", 11900, 1831.15, {}, {}, {},
     "https://matthey.com/markets/other-industrial/jewellery", 0.95},
    // Plastic
    {"Plastic", "ABS", 1050, {}, {}, 0.175, 2.6,
     "https://analyzing-testing.netzsch.com/en/polymers-netzsch-com/commodity-thermoplastics/abs-acrylonitrile-butadiene-styrene-copolymer"},
    // Platinum
    {"Platinum", "999", 21450, 2045.15, 0.38, 72, 168,
     "https://www.qcc.cuny.edu/biologicalSciences/faculty/RScal/gems/precmetal.html"
     " https://winter.group.shef.ac.uk/webelements/platinum/physics.html", 0.999},
    {"Platinum", "950 Iridium", 21400, 2053.15, {}, {}, {},
     "https://matthey.com/markets/other-industrial/jewellery", 0.95},
    {"Platinum", "950 Palladium", 20600, 2028.15, {}, {}, {},
     "https://matthey.com/markets/other-industrial/jewellery", 0.95},
    {"Platinum", "950 Cobalt", 20800, {}, {}, {}, {},
     "https://www.ganoksin.com/article/platinum-alloy-applications-for-jewelry/", 0.95},
    {"Platinum", "900 Iridium", 21500, 2053.15, {}, {}, {},
     "https://www.ganoksin.com/article/platinum-alloy-applications-for-jewelry/", 0.9},
    // Silver
    {"Silver", "999", 10490, 1234.65, 0.37, 430, 83,
     "https://winter.group.shef.ac.uk/webelements/silver/physics.html"
     " https://www.qcc.cuny.edu/biologicalSciences/faculty/RScal/gems/precmetal.html", 0.999},
    {"Silver", "925 Sterling", 10400, 1061.15, {}, {}, {},
     "https://www.goodfellow.com/usa/sterling-silver-disc-ag92-5-cu7-5-group", 0.925},
    // Stainless steel
    {"Stainless steel", "301", 7880, {}, {}, 16.2, 193,
     "https://www.azom.com/article.aspx?ArticleID=960"},
    {"Stainless steel", "302", 8000, 1673.15, {}, 16.2, 193,
     "https://aobosteel.com/stainless-steel-physical-properties-chart/"},
    {"Stainless steel", "303", 8000, 1673.15, {}, 16.2, 193,
     "https://aobosteel.com/stainless-steel-physical-properties-chart/"},
    {"Stainless steel", "304", 8000, {}, {}, 16.2, 193,
     "https://www.azom.com/article.aspx?ArticleID=965"},
    {"Stainless steel", "305", 8000, 1673.15, {}, 16.2, 193,
     "https://aobosteel.com/stainless-steel-physical-properties-chart/"},
    {"Stainless steel", "316", 8000, {}, {}, 16.3, 193,
     "https://www.azom.com/article.aspx?ArticleID=863"},
    {"Stainless steel", "321", 8027, {}, {}, 16.1, 193,
     "https://www.azom.com/article.aspx?ArticleID=967"},
    {"Stainless steel", "409", 7800, {}, {}, 25.8, 200,
     "https://www.azom.com/article.aspx?ArticleID=969"},
    {"Stainless steel", "410", 7800, {}, {}, 24.9, 200,
     "https://www.azom.com/article.aspx?ArticleID=970"},
    {"Stainless steel", "420", 7800, {}, {}, 24.9, 200,
     "https://www.azom.com/article.aspx?ArticleID=972"},
    {"Stainless steel", "430", 7750, {}, {}, 26.1, 200,
     "https://www.azom.com/article.aspx?ArticleID=996"},
    {"Stainless steel", "15-5 PH", 7800, 1673.15, {}, 17.8, 196,
     "https://aobosteel.com/stainless-steel-physical-properties-chart/"},
    {"Stainless steel", "17-4 PH", 7800, 1673.15, {}, 18.3, 196,
     "https://aobosteel.com/stainless-steel-physical-properties-chart/"},
    // Steel
    {"Steel", "1010", 7870, {}, 0.285, 49.8, 200,
     "https://www.azom.com/article.aspx?ArticleID=6539"},
    {"Steel", "1012", 7870, {}, 0.285, 49.8, 200,
     "https://www.azom.com/article.aspx?ArticleID=6578"},
    {"Steel", "1015", 7870, {}, 0.285, 51.9, 200,
     "https://www.azom.com/article.aspx?ArticleID=6579"},
    {"Steel", "1018", 7870, {}, 0.29, 51.9, 205,
     "https://www.azom.com/article.aspx?ArticleID=9138"},
    {"Steel", "1541", 7865, {}, 0.285, {}, 200,
     "https://www.azom.com/article.aspx?ArticleID=6610"},
    {"Steel", "4140", 7850, 1689.15, 0.285, 42.6, 200,
     "https://www.azom.com/article.aspx?ArticleID=6769"},
    {"Steel", "A36", 7850, {}, 0.26, {}, 200,
     "https://www.azom.com/article.aspx?ArticleID=6117"},
    // Titanium
    {"Titanium", "Grade 2", 4510, 1933.15, 0.37, 21.97, 112.5,
     "https://www.azom.com/article.aspx?ArticleID=9413"},
    {"Titanium", "Grade 4", 4510, 1933.15, 0.37, 16.95, 112.5,
     "https://www.azom.com/article.aspx?ArticleID=9414"},
    {"Titanium", "Grade 5", 4430, 1947.15, 0.31, 6.6, 112.5,
     "https://www.azom.com/article.aspx?ArticleID=9299"},
    {"Titanium", "6Al-4V", 4430, 1947.15, 0.31, 6.6, 112.5,
     "https://www.azom.com/article.aspx?ArticleID=9299"},
    // Zinc
    {"Zinc", "190", 7170, 695.15, {}, 104.7, {},
     "https://artazn.com/wp-content/uploads/2026/03/Technical-Brief-Physical-and-Mechanical-Properties-of-Solid-Zinc-Strip-2026.pdf"},
    {"Zinc", "310", 7140, {}, {}, {}, {},
     "https://heckmannbuildingprods.com/pdfs/Zinc-Alloy-SDS.PDF"},
    {"Zinc", "500", 7140, 692.15, {}, 104.7, {},
     "https://artazn.com/wp-content/uploads/2026/03/Technical-Brief-Physical-and-Mechanical-Properties-of-Solid-Zinc-Strip-2026.pdf"},
    {"Zinc", "700", 7140, {}, {}, {}, {},
     "https://heckmannbuildingprods.com/pdfs/Zinc-Alloy-SDS.PDF"},
    {"Zinc", "720", 7140, {}, {}, {}, {},
     "https://heckmannbuildingprods.com/pdfs/Zinc-Alloy-SDS.PDF"},
    {"Zinc", "750", 7170, 695.15, {}, 104.7, {},
     "https://artazn.com/wp-content/uploads/2026/03/Technical-Brief-Physical-and-Mechanical-Properties-of-Solid-Zinc-Strip-2026.pdf"},
};
// clang-format on

std::vector<Material> LoadMaterials() {
  std::vector<Material> materials;
  for (const auto& row : kRows) {
    Material material{};
    material.family = row.family;
    material.grade = row.grade;
    material.density = units::density::kilograms_per_cubic_meter_t{row.density};
    if (row.melting_point) {
      material.melting_point = units::temperature::kelvin_t{*row.melting_point};
    }
    material.poissons_ratio = row.poissons_ratio;
    material.thermal_conductivity = row.thermal_conductivity;
    if (row.elastic_modulus) {
      material.elastic_modulus =
          units::pressure::pascal_t{*row.elastic_modulus * 1e9};
    }
    material.source = row.source;
    material.fineness = row.fineness;
    materials.push_back(material);
  }
  return materials;
}
} // namespace

const std::vector<Material>& Materials() {
  static const std::vector<Material> kMaterials = LoadMaterials();
  return kMaterials;
}

std::vector<std::string_view> MaterialFamilies() {
  std::vector<std::string_view> families;
  for (const auto& material : Materials()) {
    if (std::find(families.begin(), families.end(), material.family) ==
        families.end()) {
      families.push_back(material.family);
    }
  }
  return families;
}

std::vector<Material> MaterialsInFamily(std::string_view family) {
  std::vector<Material> materials;
  for (const auto& material : Materials()) {
    if (base::SameName(material.family, family)) {
      materials.push_back(material);
    }
  }
  if (materials.empty()) {
    throw std::invalid_argument("Unknown material: " + std::string(family));
  }
  return materials;
}

const Material& FindMaterial(std::string_view family, std::string_view grade) {
  bool family_found = false;
  for (const auto& material : Materials()) {
    if (base::SameName(material.family, family)) {
      family_found = true;
      if (base::SameName(material.grade, grade)) {
        return material;
      }
    }
  }
  if (!family_found) {
    throw std::invalid_argument("Unknown material: " + std::string(family));
  }
  throw std::invalid_argument("Unknown grade for " + std::string(family) +
                              ": " + std::string(grade));
}
} // namespace hexametric::core::materials
