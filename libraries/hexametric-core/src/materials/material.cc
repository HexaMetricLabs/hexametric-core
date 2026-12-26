/**
 * @file material.cc
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Material data and lookup.
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
 * @license This project is released under the MIT license, see LICENSE.
 */
#include "hexametric/hexametric-core/materials/material.h" // for Material

#include <algorithm> // for std::find, std::stable_sort
#include <cmath>     // for std::isfinite
#include <sstream>   // for std::istringstream
#include <stdexcept> // for std::invalid_argument
#include <string>    // for std::string
#include <utility>   // for std::pair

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
  std::vector<std::string_view> aliases = {};
  std::optional<double> glass_transition = {}; // K
};

// Typical values from the listed source, converted to SI units:
// - Where the source gives a range, this is the middle of the range.
// - For copper.org, Poisson's ratio is calculated from the listed modulus of
//   elasticity and modulus of rigidity, and left out if it is implausible.
// - 1751 Class 3 is taken as C17510, the RWMA class 3 copper.
// - Fineness is the nominal hallmark, not the slightly higher real content.
// - Stainless steels use the EN 10088 values that Outokumpu lists.
// - The modulus of a plastic is the tensile modulus.
//
// Plastics have their ISO 1043 symbol as grade, such as PA66-GF30. Aliases are
// the numbers of other standards (UNS, EN) and common names. If a grade gets
// another name or family, keep the old one as an alias, "Family/Grade" if the
// family changed. Existing commands and the prices in the GUI depend on it.
// clang-format off
const Row kRows[] = {
    // Alloy copper
    {"Alloy copper", "145 Tellurium", 8940, 1324, 0.33, 354.8, 117,
     "https://alloys.copper.org/alloy/C14500",
     {}, {"C14500"}},
    {"Alloy copper", "172 Beryllium", 8260, 1139, 0.27, 107.3, 128,
     "https://alloys.copper.org/alloy/C17200",
     {}, {"C17200", "CW101C"}},
    {"Alloy copper", "182 Class 2", 8890, 1343, {}, 323.6, 117,
     "https://alloys.copper.org/alloy/C18200",
     {}, {"C18200"}},
    {"Alloy copper", "194 Iron", 8910, 1355, 0.33, 259.6, 121,
     "https://alloys.copper.org/alloy/C19400",
     {}, {"C19400"}},
    {"Alloy copper", "195 Iron", 8913, 1358, {}, 199, 119,
     "https://alloys.copper.org/alloy/C19500",
     {}, {"C19500"}},
    {"Alloy copper", "655 Silicon", 8530, 1244, 0.34, 36.3, 103,
     "https://alloys.copper.org/alloy/C65500",
     {}, {"C65500"}},
    {"Alloy copper", "706 Nickel", 8940, 1372, 0.32, 45, 124,
     "https://alloys.copper.org/alloy/C70600",
     {}, {"C70600", "CW352H"}},
    {"Alloy copper", "715 Nickel", 8940, 1444, 0.33, 29.4, 152,
     "https://alloys.copper.org/alloy/C71500",
     {}, {"C71500", "CW354H"}},
    {"Alloy copper", "725 Nickel", 8890, 1333, 0.33, 53.7, 138,
     "https://alloys.copper.org/alloy/C72500",
     {}, {"C72500"}},
    {"Alloy copper", "735 Nickel Silver", 8800, 1364, 0.32, 36.3, 124,
     "https://alloys.copper.org/alloy/C73500",
     {}, {"C73500"}},
    {"Alloy copper", "752 Nickel Silver", 8750, 1344, 0.32, 32.9, 124,
     "https://alloys.copper.org/alloy/C75200",
     {}, {"C75200"}},
    {"Alloy copper", "762 Nickel Silver", 8580, 1255, 0.32, 45, 124,
     "https://alloys.copper.org/alloy/C76200",
     {}, {"C76200"}},
    {"Alloy copper", "770 Nickel Silver", 8700, {}, 0.32, 29.4, 124,
     "https://alloys.copper.org/alloy/C77000",
     {}, {"C77000"}},
    {"Alloy copper", "1751 Class 3", 8770, 1303, 0.28, 207.7, 132,
     "https://alloys.copper.org/alloy/C17510",
     {}, {"C17510"}},
    {"Alloy copper", "MoldMAX HH", 8360, 1143.15, {}, 130, 131,
     "https://hkvxni.files.cmp.optimizely.com/download/32ce92cebf7511eea897020d2527510b"},
    {"Alloy copper", "PROtherm", 8830, 1313.15, {}, 250, 138,
     "https://hkvxni.files.cmp.optimizely.com/download/3256c8e8bf7511eebce2520d6e7a9410"},
    // Alloy steel
    {"Alloy steel", "4135", 7850, {}, {}, {}, {},
     "https://alloysintl.com/inventory/alloy-steel/alloy-steel-4135/",
     {}, {"G41350", "34CrMo4", "1.7220"}},
    {"Alloy steel", "4140", 7850, 1689.15, 0.285, 42.6, 200,
     "https://www.azom.com/article.aspx?ArticleID=6769",
     {}, {"Steel/4140", "G41400", "42CrMo4", "1.7225"}},
    {"Alloy steel", "4340", 7850, 1700.15, 0.285, 44.5, 200,
     "https://www.azom.com/article.aspx?ArticleID=6772",
     {}, {"G43400"}},
    // Aluminium
    {"Aluminium", "1100", 2710, {}, 0.33, 218, 68.9,
     "https://www.azom.com/article.aspx?ArticleID=6588"
     " https://www.engineeringtoolbox.com/properties-aluminum-pipe-d_1340.html",
     {}, {"A91100", "EN AW-1100", "AW-1100"}},
    {"Aluminium", "2011", 2820, {}, 0.33, 152, {},
     "https://www.azom.com/article.aspx?ArticleID=6613",
     {}, {"A92011", "EN AW-2011", "AW-2011"}},
    {"Aluminium", "2014", 2800, 783.15, 0.33, 192, 73.1,
     "https://www.azom.com/article.aspx?ArticleID=6614"
     " https://www.engineeringtoolbox.com/properties-aluminum-pipe-d_1340.html",
     {}, {"A92014", "EN AW-2014", "AW-2014"}},
    {"Aluminium", "2024", 2780, {}, {}, {}, 73,
     "https://en.wikipedia.org/wiki/2024_aluminium_alloy",
     {}, {"A92024", "EN AW-2024", "AW-2024"}},
    {"Aluminium", "3003", 2730, 917.15, 0.33, 162, 68.9,
     "https://www.azom.com/article.aspx?ArticleID=6618"
     " https://www.engineeringtoolbox.com/properties-aluminum-pipe-d_1340.html",
     {}, {"A93003", "EN AW-3003", "AW-3003"}},
    {"Aluminium", "5052", 2680, {}, 0.33, 137, 70.3,
     "https://www.azom.com/article.aspx?ArticleID=6626"
     " https://www.engineeringtoolbox.com/properties-aluminum-pipe-d_1340.html",
     {}, {"A95052", "EN AW-5052", "AW-5052"}},
    {"Aluminium", "5083", 2650, 843.15, {}, 121, 72,
     "https://www.azom.com/article.aspx?ArticleID=2804",
     {}, {"A95083", "EN AW-5083", "AW-5083"}},
    {"Aluminium", "5754", 2660, 873.15, {}, 147, 68,
     "https://www.aalco.co.uk/datasheets/Aluminium-Alloy-5754-H22-Sheet-and-Plate_153.ashx",
     {}, {"A95754", "EN AW-5754", "AW-5754"}},
    {"Aluminium", "6061", 2700, 861.15, 0.33, 167, 68.9,
     "https://www.azom.com/article.aspx?ArticleID=6636",
     {}, {"A96061", "EN AW-6061", "AW-6061"}},
    {"Aluminium", "6063", 2700, 895.15, 0.33, 218, 68.9,
     "https://www.azom.com/article.aspx?ArticleID=6637"
     " https://www.engineeringtoolbox.com/properties-aluminum-pipe-d_1340.html",
     {}, {"A96063", "EN AW-6063", "AW-6063"}},
    {"Aluminium", "6082", 2700, 828.15, {}, 180, 70,
     "https://www.azom.com/article.aspx?ArticleID=2813",
     {}, {"A96082", "EN AW-6082", "AW-6082"}},
    {"Aluminium", "7075", 2810, 750.15, 0.33, 140, 71.7,
     "https://en.wikipedia.org/wiki/7075_aluminium_alloy",
     {}, {"A97075", "EN AW-7075", "AW-7075"}},
    {"Aluminium", "A356 Cast", 2680, 830.15, 0.33, {}, 72.4,
     "https://xometry.asia/wp-content/uploads/2025/07/1774070994-A356-Datasheet.pdf",
     {}, {"A356", "A13560", "EN AC-42100"}},
    {"Aluminium", "A380 Cast", 2740, 813.15, 0.33, 96, 72,
     "https://tms.org/Communities/FTAttachments/Material%20Properties%20of%20Magnesium.pdf",
     {}, {"A380", "A13800"}},
    // Brass
    {"Brass", "240 Low", 8670, 1239, 0.33, 140.2, 110,
     "https://alloys.copper.org/alloy/C24000",
     {}, {"C24000"}},
    {"Brass", "260 Cartridge", 8530, 1189, 0.33, 121.2, 110,
     "https://alloys.copper.org/alloy/C26000",
     {}, {"C26000", "CW505L"}},
    {"Brass", "353 Leaded", 8470, 1161, 0.34, 116, 103,
     "https://alloys.copper.org/alloy/C35300",
     {}, {"C35300"}},
    {"Brass", "360", 8500, 1161, 0.32, 116, 97,
     "https://alloys.copper.org/alloy/C36000",
     {}, {"C36000", "CW603N"}},
    {"Brass", "365", 8410, 1161, 0.34, 122.9, 103,
     "https://alloys.copper.org/alloy/C36500",
     {}, {"C36500"}},
    {"Brass", "385", 8470, 1150, 0.32, 122.9, 97,
     "https://alloys.copper.org/alloy/C38500",
     {}, {"C38500", "CW614N"}},
    {"Brass", "464", 8410, 1161, 0.34, 116, 103,
     "https://alloys.copper.org/alloy/C46400",
     {}, {"C46400"}},
    // Bronze
    {"Bronze", "314 Commercial", 8830, 1283, 0.33, 180, 117,
     "https://alloys.copper.org/alloy/C31400",
     {}, {"C31400"}},
    {"Bronze", "425 Ambronze", 8780, 1283, {}, 119.4, {},
     "https://alloys.copper.org/alloy/C42500",
     {}, {"C42500"}},
    {"Bronze", "485 Naval", 8440, 1161, 0.34, 116, 103,
     "https://alloys.copper.org/alloy/C48500",
     {}, {"C48500"}},
    {"Bronze", "510 Phosphor", 8860, 1228, 0.33, 69.2, 110,
     "https://alloys.copper.org/alloy/C51000",
     {}, {"C51000"}},
    {"Bronze", "524 Phosphor", 8780, 1116, 0.33, 50.2, 110,
     "https://alloys.copper.org/alloy/C52400",
     {}, {"C52400"}},
    {"Bronze", "532 Phosphor", 8940, {}, {}, {}, {},
     "https://alloys.copper.org/alloy/C53200",
     {}, {"C53200"}},
    {"Bronze", "534 Phosphor", 8910, 1228, 0.33, 69.2, 110,
     "https://alloys.copper.org/alloy/C53400",
     {}, {"C53400"}},
    {"Bronze", "544 Phosphor", 8890, 1200, 0.34, 86.5, 103,
     "https://alloys.copper.org/alloy/C54400",
     {}, {"C54400"}},
    {"Bronze", "613 Aluminium", 7950, 1314, 0.33, 55.4, 117,
     "https://alloys.copper.org/alloy/C61300",
     {}, {"C61300"}},
    {"Bronze", "614 Aluminium", 7890, 1314, 0.33, 67.5, 117,
     "https://alloys.copper.org/alloy/C61400",
     {}, {"C61400"}},
    {"Bronze", "623 Aluminium", 7670, 1314, 0.33, 53.7, 117,
     "https://alloys.copper.org/alloy/C62300",
     {}, {"C62300"}},
    {"Bronze", "624 Aluminium", 7450, 1300, 0.33, 58.8, 117,
     "https://alloys.copper.org/alloy/C62400",
     {}, {"C62400"}},
    {"Bronze", "625 Aluminium", 7210, 1320, {}, 46.7, 110,
     "https://alloys.copper.org/alloy/C62500",
     {}, {"C62500"}},
    {"Bronze", "630 Nickel Aluminium", 7580, 1308, 0.37, 39.1, 121,
     "https://alloys.copper.org/alloy/C63000",
     {}, {"C63000"}},
    {"Bronze", "642 Silicon Aluminium", 7690, 1255, 0.33, 45, 110,
     "https://alloys.copper.org/alloy/C64200",
     {}, {"C64200"}},
    {"Bronze", "932 Bearing", 8910, 1128, {}, 58.2, 100,
     "https://alloys.copper.org/alloy/C93200",
     {}, {"C93200"}},
    {"Bronze", "954 Aluminium", 7450, 1300, {}, 58.7, 107,
     "https://alloys.copper.org/alloy/C95400",
     {}, {"C95400"}},
    {"Bronze", "AMPCO 18", 7450, {}, {}, 63, {},
     "https://www.ampcometal.com/documents/Technical-Datasheet-AMPCO-18-EN.pdf"},
    {"Bronze", "AMPCO 21", 7200, {}, {}, 42, {},
     "https://www.ampcometal.com/documents/Technical-Datasheet-AMPCO-21-EN.pdf"},
    {"Bronze", "Oilite SAE 841", 6600, {}, {}, {}, {},
     "https://nationalbronze.com/sae-841-bronze-bearings.php"},
    // Cast iron
    {"Cast iron", "Ductile", 7200, {}, 0.28, 36.1, 179,
     "https://www.azom.com/article.aspx?ArticleID=5563",
     {}, {"Nodular", "Spheroidal", "GJS", "GGG"}},
    {"Cast iron", "Grey", 7200, {}, 0.28, 46.9, 89.6,
     "https://www.azom.com/article.aspx?ArticleID=5563",
     {}, {"Gray", "Lamellar", "GJL", "GG"}},
    // Concrete
    {"Concrete", "Dense", 2200, {}, 0.15, 1.4, 17,
     "https://www.engineeringtoolbox.com/density-solids-d_1265.html"
     " https://www.engineeringtoolbox.com/thermal-conductivity-d_429.html"
     " https://www.engineeringtoolbox.com/poissons-ratio-d_1224.html"
     " https://www.engineeringtoolbox.com/young-modulus-d_417.html"},
    {"Concrete", "Medium", 1500, {}, {}, 0.55, {},
     "https://www.engineeringtoolbox.com/density-solids-d_1265.html"
     " https://www.engineeringtoolbox.com/thermal-conductivity-d_429.html"},
    {"Concrete", "Lightweight", 725, {}, {}, 0.2, {},
     "https://www.engineeringtoolbox.com/density-solids-d_1265.html"
     " https://www.engineeringtoolbox.com/thermal-conductivity-d_429.html"},
    // Copper
    {"Copper", "101", 8940, 1356, 0.33, 391.1, 117,
     "https://alloys.copper.org/alloy/C10100",
     {}, {"C10100", "CW009A", "Cu-OFE"}},
    {"Copper", "102", 8940, 1356, 0.33, 391.1, 117,
     "https://alloys.copper.org/alloy/C10200",
     {}, {"C10200", "CW008A", "Cu-OF"}},
    {"Copper", "103", 8940, 1356, 0.33, 386, 117,
     "https://alloys.copper.org/alloy/C10300",
     {}, {"C10300"}},
    {"Copper", "110", 8910, 1338, 0.33, 391.1, 117,
     "https://alloys.copper.org/alloy/C11000",
     {}, {"C11000", "CW004A", "Cu-ETP"}},
    {"Copper", "122", 8940, {}, 0.33, 339.2, 117,
     "https://alloys.copper.org/alloy/C12200",
     {}, {"C12200", "CW024A", "Cu-DHP"}},
    // Glass and ceramic
    {"Glass and ceramic", "Alumina 99.5", 3890, 2288.15, {}, 26, {},
     "https://www.azom.com/article.aspx?ArticleID=52",
     {}, {"Alumina", "Al2O3"}},
    {"Glass and ceramic", "Soda-lime glass", 2520, {}, 0.22, 1, 72,
     "https://en.wikipedia.org/wiki/Soda%E2%80%93lime_glass"
     " https://www.engineeringtoolbox.com/poissons-ratio-d_1224.html",
     {}, {"Glass", "Window glass", "Float glass"}},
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
    {"Gold", "10k Yellow", 11910, {}, {}, {}, {},
     "https://www.flume.de/media/4b/38/62/1671071625/pimFile_0000006262.pdf", 0.417},
    {"Gold", "9k Yellow", 11200, 1153.15, {}, {}, {},
     "https://www.cooksongold.com/downloads/files/bullion/9ctDF_properties_sheet.pdf", 0.375},
    {"Gold", "9k Rose", 11100, 1173.15, {}, {}, {},
     "https://www.cooksongold.com/downloads/files/bullion/9ctMR_properties_sheet.pdf", 0.375},
    {"Gold", "9k White", 11000, 1248.15, {}, {}, {},
     "https://www.cooksongold.com/downloads/files/bullion/9ctHW_properties_sheet.pdf", 0.375},
    {"Gold", "8k Yellow", 10600, 1123.15, {}, {}, {},
     "https://www.agosi.de/wp-content/uploads/2015/09/AG_AgosiFibel.pdf", 0.333},
    // Laminate
    {"Laminate", "Carbon fibre fabric", 1600, {}, 0.1, {}, 70,
     "http://www.performance-composites.com/carbonfibre/mechanicalproperties_2.asp",
     {}, {"CFRP", "Carbon fiber fabric", "EP-CF"}},
    {"Laminate", "FR-4", 1800, {}, 0.17, 0.32, 23.4,
     "https://en.wikipedia.org/wiki/FR-4",
     {}, {"G10"}, 443.15},
    {"Laminate", "Glass fibre fabric", 1900, {}, 0.2, {}, 25,
     "http://www.performance-composites.com/carbonfibre/mechanicalproperties_2.asp",
     {}, {"GFRP", "Glass fiber fabric", "EP-GF"}},
    // Magnesium
    {"Magnesium", "AZ31B", 1770, {}, 0.35, 96, 44.8,
     "https://www.azom.com/article.aspx?ArticleID=6707",
     {}, {"AZ31", "M11311"}},
    {"Magnesium", "AZ91D Cast", 1810, 743.15, 0.35, 72.7, 45,
     "https://www.azom.com/article.aspx?ArticleID=9219"
     " https://tms.org/Communities/FTAttachments/Material%20Properties%20of%20Magnesium.pdf",
     {}, {"AZ91", "AZ91D", "M11916"}},
    // Nickel
    {"Nickel", "201", 8890, 1708.15, {}, 79.3, {},
     "https://www.specialmetals.com/documents/technical-bulletins/nickel-200.pdf",
     {}, {"N02201", "2.4068"}},
    {"Nickel", "220", 8910, 1723.15, {}, 59, {},
     "https://www.azom.com/article.aspx?ArticleID=7705",
     {}, {"N02220"}},
    {"Nickel", "400", 8800, 1573.15, 0.32, 22, 179,
     "https://www.specialmetals.com/documents/technical-bulletins/monel-alloy-400.pdf",
     {}, {"Monel 400", "N04400", "2.4360"}},
    {"Nickel", "Hastelloy C-276", 8890, 1596.15, 0.31, 10.5, 205,
     "https://haynesintl.com/wp-content/uploads/2024/05/c-276.pdf",
     {}, {"C-276", "Alloy C-276", "N10276", "2.4819"}},
    {"Nickel", "Inconel 625", 8440, 1563.15, 0.278, 9.8, 207.5,
     "https://www.specialmetals.com/documents/technical-bulletins/inconel/inconel-alloy-625.pdf",
     {}, {"625", "Alloy 625", "N06625", "2.4856"}},
    {"Nickel", "Inconel 718", 8190, 1533.15, 0.294, 11.4, 200,
     "https://www.specialmetals.com/documents/technical-bulletins/inconel/inconel-alloy-718.pdf"
     " https://www.azom.com/article.aspx?ArticleID=4459",
     {}, {"718", "Alloy 718", "N07718", "2.4668"}},
    {"Nickel", "Invar 36", 8055, {}, {}, 10.5, {},
     "https://www.hightempmetals.com/techdata/hitempInvar36data.php",
     {}, {"Invar", "Alloy 36", "FeNi36", "K93600", "1.3912"}},
    // Other metal
    {"Other metal", "Lead", 11340, 600.61, 0.44, 35, 16,
     "https://winter.group.shef.ac.uk/webelements/lead/physics.html"
     " https://winter.group.shef.ac.uk/webelements/lead/",
     {}, {"Pb"}},
    {"Other metal", "Tin", 7310, 505.08, 0.36, 66.6, 50,
     "https://winter.group.shef.ac.uk/webelements/tin/physics.html"
     " https://winter.group.shef.ac.uk/webelements/tin/",
     {}, {"Sn"}},
    {"Other metal", "Tungsten", 19250, 3695, 0.28, 174, 411,
     "https://winter.group.shef.ac.uk/webelements/tungsten/physics.html"
     " https://winter.group.shef.ac.uk/webelements/tungsten/",
     {}, {"W", "Wolfram"}},
    // Palladium
    {"Palladium", "999", 12023, {}, 0.39, 72, 121,
     "https://winter.group.shef.ac.uk/webelements/palladium/physics.html", 0.999},
    {"Palladium", "950 Ruthenium", 11900, 1831.15, {}, {}, {},
     "https://matthey.com/markets/other-industrial/jewellery", 0.95},
    {"Palladium", "500 Silver", 11100, 1473.15, {}, {}, {},
     "https://www.agosi.de/wp-content/uploads/2015/09/AG_AgosiFibel.pdf", 0.5},
    // Plastic
    {"Plastic", "ABS", 1050, {}, {}, 0.175, 2.6,
     "https://analyzing-testing.netzsch.com/en/polymers-netzsch-com/commodity-thermoplastics/abs-acrylonitrile-butadiene-styrene-copolymer"
     " https://www.ensingerplastics.com/en/shapes/tecaran-abs-grey",
     {}, {}, 377.15},
    {"Plastic", "ASA", 1070, {}, {}, {}, 1.65,
     "https://storage.googleapis.com/prusa3d-content-prod-14e8-wordpress-prusament-prod/2024/05/bc8551ef-tds_prusament-asa_2024_en.pdf"},
    {"Plastic", "PA6", 1140, 494.15, {}, 0.37, 3.3,
     "https://www.ensingerplastics.com/en/shapes/pa6-tecamid-6-natural",
     {}, {"Nylon 6", "Polyamide 6"}, 318.15},
    {"Plastic", "PA12", 1020, 453.15, {}, 0.3, 1.8,
     "https://www.ensingerplastics.com/en/shapes/pa12-tecamid-12-natural",
     {}, {"Nylon 12", "Polyamide 12"}, 310.15},
    {"Plastic", "PA66", 1150, 531.15, {}, 0.36, 3.5,
     "https://www.ensingerplastics.com/en/shapes/pa66-tecamid-66-natural",
     {}, {"Nylon 66", "Polyamide 66"}, 320.15},
    {"Plastic", "PC", 1190, {}, {}, 0.25, 2.2,
     "https://www.ensingerplastics.com/en/shapes/polycarbonate-tecanat-natural",
     {}, {"Polycarbonate", "Lexan", "Makrolon"}, 422.15},
    {"Plastic", "PE-HD", 960, {}, {}, 0.465, 1,
     "https://www.roechling.com/fileadmin/assets/Technical%20Data%20Sheet%20Polystone%C2%AE%20G%20CubX%C2%AE%20UV-stabilized%20white%20591236%20PT_BR.pdf"
     " https://www.engineeringtoolbox.com/thermal-conductivity-d_429.html",
     {}, {"HDPE"}},
    {"Plastic", "PE-LD", 910, {}, {}, 0.33, 0.28,
     "https://www.engineeringtoolbox.com/density-solids-d_1265.html"
     " https://www.engineeringtoolbox.com/thermal-conductivity-d_429.html"
     " https://www.engineeringtoolbox.com/young-modulus-d_417.html",
     {}, {"LDPE"}},
    {"Plastic", "PE-UHMW", 930, 408.15, {}, 0.409, 0.552,
     "https://www.polymershapes.com/wp-content/uploads/2020/09/Material_Data_TIVAR_1000_UHMW-PE.pdf",
     {}, {"UHMWPE", "PE1000"}},
    {"Plastic", "PEEK", 1310, 614.15, {}, 0.27, 4.2,
     "https://www.ensingerplastics.com/en/shapes/peek-tecapeek-natural",
     {}, {}, 423.15},
    {"Plastic", "PEI", 1280, {}, {}, 0.21, 3.2,
     "https://www.ensingerplastics.com/en/shapes/tecapei-natural",
     {}, {"Ultem"}, 489.15},
    {"Plastic", "PET", 1360, 517.15, {}, 0.31, 3.1,
     "https://www.ensingerplastics.com/en/shapes/tecapet-white",
     {}, {"Polyester"}, 354.15},
    {"Plastic", "PETG", 1270, {}, {}, {}, 1.55,
     "https://storage.googleapis.com/prusa3d-content-prod-14e8-wordpress-prusament-prod/2023/10/9f8d2165-tds_prusament-petg_n_en.pdf",
     {}, {"PET-G"}},
    {"Plastic", "PLA", 1240, 418.15, {}, {}, 3.6,
     "https://datasheet.sic-components.com/TechnicalDataSheet_4043D_3D-monofilament_pdf.pdf%3Fla%3Den",
     {}, {"Polylactide", "Polylactic acid"}, 330.65},
    {"Plastic", "PMMA", 1190, {}, {}, 0.19, 3.3,
     "https://www.voskunststoffen.nl/files/162410/PLEXIGLAS%20GS%20XT.pdf",
     {}, {"Acrylic", "Plexiglas", "Perspex"}},
    {"Plastic", "PMP", 830, {}, {}, {}, 1,
     "https://www.ensingerplastics.com/en/shapes/tecafine-pmp-natural",
     {}, {"TPX"}},
    {"Plastic", "POM-C", 1410, 439.15, {}, 0.39, 2.8,
     "https://www.ensingerplastics.com/en/shapes/acetal-tecaform-ah-natural",
     {}, {"POM", "Acetal"}, 213.15},
    {"Plastic", "POM-H", 1430, 455.15, {}, 0.43, 3.4,
     "https://www.ensingerplastics.com/en/shapes/acetal-tecaform-ad-natural-",
     {}, {"Delrin"}, 213.15},
    {"Plastic", "PP", 920, {}, {}, 0.16, 1.5,
     "https://www.roechling.com/fileadmin/assets/70/50/Polystone%C2%AE%20PP%20homopolymer%20grey%20%E2%80%93%20Technical%20Data%20Sheet%20%28EN%29%20%5B775070%5D.pdf"
     " https://www.engineeringtoolbox.com/thermal-conductivity-d_429.html",
     {}, {"Polypropylene"}},
    {"Plastic", "PPS", 1360, 554.15, {}, 0.25, 4,
     "https://www.ensingerplastics.com/en/shapes/pps-tecatron-sx-natural",
     {}, {}, 370.15},
    {"Plastic", "PPSU", 1310, {}, {}, 0.25, 2.3,
     "https://www.ensingerplastics.com/en/shapes/ppsu-biocompatible-tecason-p-mt-black",
     {}, {}, 491.15},
    {"Plastic", "PS", 1050, {}, 0.34, {}, 3.25,
     "https://www.perspex.co.uk/Perspex/media/General/technical-library/Typical%20Physical%20Properties/Polystyrene-Typical-Physical-Properties.pdf"
     " https://www.engineeringtoolbox.com/poissons-ratio-d_1224.html"
     " https://www.engineeringtoolbox.com/young-modulus-d_417.html",
     {}, {"Polystyrene", "GPPS"}},
    {"Plastic", "PSU", 1240, {}, {}, 0.21, 2.7,
     "https://www.ensingerplastics.com/en/shapes/tecason-s-natural-",
     {}, {"Polysulfone"}, 461.15},
    {"Plastic", "PTFE", 2150, {}, {}, 0.2, {},
     "https://www.ensingerplastics.com/en/shapes/tecaflon-ptfe-natural",
     {}, {"Teflon"}},
    {"Plastic", "PVC-U", 1405, {}, {}, 0.19, 3.25,
     "https://www.engineeringtoolbox.com/density-solids-d_1265.html"
     " https://www.engineeringtoolbox.com/thermal-conductivity-d_429.html"
     " https://www.engineeringtoolbox.com/young-modulus-d_417.html",
     {}, {"PVC", "UPVC"}},
    {"Plastic", "PVDF", 1780, 444.15, {}, 0.25, 2.2,
     "https://www.ensingerplastics.com/en/shapes/tecaflon-pvdf-natural",
     {}, {"Kynar"}, 233.15},
    {"Plastic", "TPU 95A", 1250, {}, {}, {}, {},
     "https://storage.googleapis.com/prusa3d-content-prod-14e8-wordpress-prusament-prod/2025/05/80316f6d-tds-prusament_tpu_95a_en-1.pdf",
     {}, {"TPU"}},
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
    {"Platinum", "900 Palladium", 19800, 2013.15, {}, {}, {},
     "https://matthey.com/markets/other-industrial/jewellery", 0.9},
    {"Platinum", "850 Iridium", 21500, 2073.15, {}, {}, {},
     "https://matthey.com/markets/other-industrial/jewellery", 0.85},
    {"Platinum", "850 Palladium", 19100, 2003.15, {}, {}, {},
     "https://matthey.com/markets/other-industrial/jewellery", 0.85},
    // Reinforced plastic
    {"Reinforced plastic", "PA6-GF30", 1360, 491.15, {}, 0.41, 5.7,
     "https://www.ensingerplastics.com/en/shapes/pa6-tecamid-6-gf30-black",
     {}, {}, 322.15},
    {"Reinforced plastic", "PA66-GF30", 1340, 527.15, {}, 0.39, 5.5,
     "https://www.ensingerplastics.com/en/shapes/pa66-tecamid-66-gf30-black",
     {}, {}, 321.15},
    {"Reinforced plastic", "PC-GF30", 1420, {}, {}, 0.32, 4.4,
     "https://www.ensingerplastics.com/en/shapes/glass-filled-tecanat-gf30-natural",
     {}, {}, 420.15},
    {"Reinforced plastic", "PEEK-CF30", 1380, 614.15, {}, 0.66, 6,
     "https://www.ensingerplastics.com/en/shapes/peek-tecapeek-cf30-black",
     {}, {}, 420.15},
    {"Reinforced plastic", "PEEK-GF30", 1530, 614.15, {}, 0.35, 6.3,
     "https://www.ensingerplastics.com/en/shapes/peek-tecapeek-gf30-natural",
     {}, {}, 420.15},
    {"Reinforced plastic", "PLA-CF", 1290, {}, {}, {}, {},
     "https://wiki.polymaker.com/polymaker-products/polymaker-filaments/technical-data-at-a-glance"},
    {"Reinforced plastic", "PPS-GF40", 1630, 553.15, {}, 0.35, 6.5,
     "https://www.ensingerplastics.com/en/shapes/tecatron-gf40-natural",
     {}, {}, 366.15},
    // Rubber
    {"Rubber", "Natural", 920, {}, 0.49, 0.13, {},
     "https://www.engineeringtoolbox.com/density-solids-d_1265.html"
     " https://www.engineeringtoolbox.com/thermal-conductivity-d_429.html"
     " https://www.engineeringtoolbox.com/poissons-ratio-d_1224.html",
     {}, {"NR"}},
    {"Rubber", "Soft", 1100, {}, 0.49, {}, {},
     "https://www.engineeringtoolbox.com/density-solids-d_1265.html"
     " https://www.engineeringtoolbox.com/poissons-ratio-d_1224.html"},
    {"Rubber", "Hard", 1200, {}, {}, {}, {},
     "https://www.engineeringtoolbox.com/density-solids-d_1265.html"},
    // Silver
    {"Silver", "999", 10490, 1234.65, 0.37, 430, 83,
     "https://winter.group.shef.ac.uk/webelements/silver/physics.html"
     " https://www.qcc.cuny.edu/biologicalSciences/faculty/RScal/gems/precmetal.html",
     0.999, {"Fine"}},
    {"Silver", "970", 10400, 1183.15, {}, {}, {},
     "https://www.agosi.de/wp-content/uploads/2015/09/AG_AgosiFibel.pdf", 0.97},
    {"Silver", "935", 10400, 1093.15, {}, {}, {},
     "https://www.agosi.de/wp-content/uploads/2015/09/AG_AgosiFibel.pdf", 0.935},
    {"Silver", "925 Sterling", 10400, 1061.15, {}, {}, {},
     "https://www.goodfellow.com/usa/sterling-silver-disc-ag92-5-cu7-5-group",
     0.925, {"925", "Sterling"}},
    {"Silver", "835", 10200, 1053.15, {}, {}, {},
     "https://www.agosi.de/wp-content/uploads/2015/09/AG_AgosiFibel.pdf", 0.835},
    // Stainless steel
    {"Stainless steel", "15-5 PH", 7800, 1673.15, {}, 17.8, 196,
     "https://aobosteel.com/stainless-steel-physical-properties-chart/",
     {}, {"S15500", "1.4545"}},
    {"Stainless steel", "17-4 PH", 7800, 1673.15, {}, 16, 200,
     "https://www.outokumpu.com/-/media/from-sharepoint/documents/product/outokumpu-steel-grades-properties-global-standards.pdf"
     " https://aobosteel.com/stainless-steel-physical-properties-chart/",
     {}, {"S17400", "1.4542"}},
    {"Stainless steel", "301", 7900, {}, {}, 15, 200,
     "https://www.outokumpu.com/-/media/from-sharepoint/documents/product/outokumpu-steel-grades-properties-global-standards.pdf",
     {}, {"S30100", "1.4310"}},
    {"Stainless steel", "302", 8000, 1673.15, {}, 16.2, 193,
     "https://aobosteel.com/stainless-steel-physical-properties-chart/",
     {}, {"S30200"}},
    {"Stainless steel", "303", 7900, 1673.15, {}, 15, 200,
     "https://www.outokumpu.com/-/media/from-sharepoint/documents/product/outokumpu-steel-grades-properties-global-standards.pdf"
     " https://aobosteel.com/stainless-steel-physical-properties-chart/",
     {}, {"S30300", "1.4305"}},
    {"Stainless steel", "304", 7900, {}, {}, 15, 200,
     "https://www.outokumpu.com/-/media/from-sharepoint/documents/product/outokumpu-steel-grades-properties-global-standards.pdf",
     {}, {"S30400", "1.4301"}},
    {"Stainless steel", "304L", 7900, {}, {}, 15, 200,
     "https://www.outokumpu.com/-/media/from-sharepoint/documents/product/outokumpu-steel-grades-properties-global-standards.pdf",
     {}, {"S30403", "1.4307"}},
    {"Stainless steel", "305", 7900, 1673.15, {}, 15, 200,
     "https://www.outokumpu.com/-/media/from-sharepoint/documents/product/outokumpu-steel-grades-properties-global-standards.pdf"
     " https://aobosteel.com/stainless-steel-physical-properties-chart/",
     {}, {"S30500", "1.4303"}},
    {"Stainless steel", "316", 8000, {}, {}, 15, 200,
     "https://www.outokumpu.com/-/media/from-sharepoint/documents/product/outokumpu-steel-grades-properties-global-standards.pdf",
     {}, {"S31600", "1.4401"}},
    {"Stainless steel", "316L", 8000, {}, {}, 15, 200,
     "https://www.outokumpu.com/-/media/from-sharepoint/documents/product/outokumpu-steel-grades-properties-global-standards.pdf",
     {}, {"S31603", "1.4404"}},
    {"Stainless steel", "316Ti", 8000, {}, {}, 15, 200,
     "https://www.outokumpu.com/-/media/from-sharepoint/documents/product/outokumpu-steel-grades-properties-global-standards.pdf",
     {}, {"S31635", "1.4571"}},
    {"Stainless steel", "321", 7900, {}, {}, 15, 200,
     "https://www.outokumpu.com/-/media/from-sharepoint/documents/product/outokumpu-steel-grades-properties-global-standards.pdf",
     {}, {"S32100", "1.4541"}},
    {"Stainless steel", "409", 7700, {}, {}, 25, 220,
     "https://www.outokumpu.com/-/media/from-sharepoint/documents/product/outokumpu-steel-grades-properties-global-standards.pdf",
     {}, {"S40900", "1.4512"}},
    {"Stainless steel", "410", 7700, {}, {}, 30, 215,
     "https://www.outokumpu.com/-/media/from-sharepoint/documents/product/outokumpu-steel-grades-properties-global-standards.pdf",
     {}, {"S41000", "1.4006"}},
    {"Stainless steel", "420", 7700, {}, {}, 30, 215,
     "https://www.outokumpu.com/-/media/from-sharepoint/documents/product/outokumpu-steel-grades-properties-global-standards.pdf",
     {}, {"S42000", "1.4021"}},
    {"Stainless steel", "430", 7700, {}, {}, 25, 220,
     "https://www.outokumpu.com/-/media/from-sharepoint/documents/product/outokumpu-steel-grades-properties-global-standards.pdf",
     {}, {"S43000", "1.4016"}},
    {"Stainless steel", "440C", 7650, {}, {}, 24.2, 200,
     "https://www.azom.com/article.aspx?ArticleID=1024",
     {}, {"S44004", "1.4125"}},
    {"Stainless steel", "904L", 8000, {}, {}, 12, 195,
     "https://www.outokumpu.com/-/media/from-sharepoint/documents/product/outokumpu-steel-grades-properties-global-standards.pdf",
     {}, {"N08904", "1.4539"}},
    {"Stainless steel", "2205 Duplex", 7800, {}, {}, 15, 200,
     "https://www.outokumpu.com/-/media/from-sharepoint/documents/product/outokumpu-steel-grades-properties-global-standards.pdf",
     {}, {"2205", "S32205", "S31803", "1.4462"}},
    {"Stainless steel", "2507 Super duplex", 7800, {}, {}, 15, 200,
     "https://www.outokumpu.com/-/media/from-sharepoint/documents/product/outokumpu-steel-grades-properties-global-standards.pdf",
     {}, {"2507", "S32750", "1.4410"}},
    // Steel
    {"Steel", "1010", 7870, {}, 0.285, 49.8, 200,
     "https://www.azom.com/article.aspx?ArticleID=6539",
     {}, {"G10100"}},
    {"Steel", "1012", 7870, {}, 0.285, 49.8, 200,
     "https://www.azom.com/article.aspx?ArticleID=6578",
     {}, {"G10120"}},
    {"Steel", "1015", 7870, {}, 0.285, 51.9, 200,
     "https://www.azom.com/article.aspx?ArticleID=6579",
     {}, {"G10150"}},
    {"Steel", "1018", 7870, {}, 0.29, 51.9, 205,
     "https://www.azom.com/article.aspx?ArticleID=9138",
     {}, {"G10180"}},
    {"Steel", "1045", 7870, {}, 0.29, {}, 200,
     "https://www.azom.com/article.aspx?ArticleID=6130",
     {}, {"G10450", "C45", "1.0503"}},
    {"Steel", "1541", 7865, {}, 0.285, {}, 200,
     "https://www.azom.com/article.aspx?ArticleID=6610",
     {}, {"G15410"}},
    {"Steel", "A36", 7850, {}, 0.26, {}, 200,
     "https://www.azom.com/article.aspx?ArticleID=6117",
     {}, {"K02600"}},
    {"Steel", "S235", 7850, {}, 0.3, {}, 210,
     "https://cdn.eurocodeapplied.com/design/en1993/steel-design-properties",
     {}, {"S235JR", "1.0038", "St 37"}},
    {"Steel", "S275", 7850, {}, 0.3, {}, 210,
     "https://cdn.eurocodeapplied.com/design/en1993/steel-design-properties",
     {}, {"S275JR", "1.0044", "St 44"}},
    {"Steel", "S355", 7850, {}, 0.3, {}, 210,
     "https://cdn.eurocodeapplied.com/design/en1993/steel-design-properties",
     {}, {"S355JR", "S355J2", "1.0045", "1.0577", "St 52"}},
    // Titanium
    {"Titanium", "Grade 2", 4510, 1933.15, 0.37, 21.97, 112.5,
     "https://www.azom.com/article.aspx?ArticleID=9413",
     {}, {"R50400", "3.7035"}},
    {"Titanium", "Grade 4", 4510, 1933.15, 0.37, 16.95, 112.5,
     "https://www.azom.com/article.aspx?ArticleID=9414",
     {}, {"R50700", "3.7065"}},
    {"Titanium", "Grade 5", 4430, 1877.15, 0.31, 6.6, 112.5,
     "https://www.azom.com/article.aspx?ArticleID=9299"
     " https://kyocera-sgstool.co.uk/titanium-resources/titanium-information-everything-you-need-to-know/ti-6al-4v-grade-5-titanium-alloy-data-sheet/",
     {}, {"6Al-4V", "Ti-6Al-4V", "TiAl6V4", "R56400", "3.7165"}},
    // Tool steel
    {"Tool steel", "A2", 7860, 1697.15, 0.285, {}, 200,
     "https://www.azom.com/article.aspx?ArticleID=6218",
     {}, {"T30102", "1.2363", "X100CrMoV5"}},
    {"Tool steel", "D2", 7700, 1694.15, 0.285, {}, 200,
     "https://www.azom.com/article.aspx?ArticleID=6214",
     {}, {"T30402", "1.2379", "X153CrMoV12"}},
    {"Tool steel", "H13", 7800, 1700.15, 0.285, 28.6, 215,
     "https://www.azom.com/article.aspx?ArticleID=9107",
     {}, {"T20813", "1.2344", "X40CrMoV5-1"}},
    {"Tool steel", "M2", 8160, {}, 0.285, {}, 200,
     "https://www.azom.com/article.aspx?ArticleID=6174",
     {}, {"T11302", "1.3343", "HS6-5-2C"}},
    {"Tool steel", "O1", 7810, 1694.15, {}, {}, 193,
     "https://www.azom.com/article.aspx?ArticleID=6229",
     {}, {"T31501", "1.2510", "100MnCrW4"}},
    // Wood
    {"Wood", "Balsa", 125, {}, {}, {}, {},
     "https://www.engineeringtoolbox.com/wood-density-d_40.html"},
    {"Wood", "Beech", 800, {}, {}, {}, {},
     "https://www.engineeringtoolbox.com/wood-density-d_40.html"},
    {"Wood", "Birch", 640, {}, {}, {}, {},
     "https://www.engineeringtoolbox.com/wood-density-d_40.html"},
    {"Wood", "Maple", 685, {}, {}, {}, {},
     "https://www.engineeringtoolbox.com/wood-density-d_40.html"},
    {"Wood", "Oak", 750, {}, {}, 0.17, {},
     "https://www.engineeringtoolbox.com/wood-density-d_40.html"
     " https://www.engineeringtoolbox.com/thermal-conductivity-d_429.html"},
    {"Wood", "Pine", 510, {}, {}, {}, {},
     "https://www.engineeringtoolbox.com/wood-density-d_40.html",
     {}, {"Scots pine"}},
    {"Wood", "Plywood", 540, {}, {}, 0.13, {},
     "https://www.engineeringtoolbox.com/density-solids-d_1265.html"
     " https://www.engineeringtoolbox.com/thermal-conductivity-d_429.html"},
    {"Wood", "Spruce", 430, {}, {}, {}, {},
     "https://www.engineeringtoolbox.com/wood-density-d_40.html",
     {}, {"Norway spruce"}},
    {"Wood", "Teak", 820, {}, {}, {}, {},
     "https://www.engineeringtoolbox.com/wood-density-d_40.html"},
    {"Wood", "Walnut", 570, {}, {}, {}, {},
     "https://www.engineeringtoolbox.com/wood-density-d_40.html",
     {}, {"European walnut"}},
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
    {"Zinc", "Zamak 3", 6600, 654.15, {}, 113, {},
     "https://diecasting.zinc.org/properties/en/alloy_properties/eng_prop_a_physical-properties/",
     {}, {"ZP3", "ZP0400", "ZL0400", "Z33520", "Zamac 3"}},
    {"Zinc", "Zamak 5", 6760, 653.15, {}, 108.9, {},
     "https://diecasting.zinc.org/properties/en/alloy_properties/eng_prop_a_physical-properties/",
     {}, {"ZP5", "ZP0410", "ZL0410", "Z35531", "Zamac 5"}},
};
// clang-format on

// Other names of families
const std::pair<std::string_view, std::string_view> kFamilyAliases[] = {
    {"Aluminum", "Aluminium"},
    {"Stainless", "Stainless steel"},
    {"Plastics", "Plastic"},
};

/**
 * @brief Replace another name of a family by the name in the table
 */
std::string_view ResolveFamily(std::string_view name) {
  for (const auto& [alias, family] : kFamilyAliases) {
    if (base::SameName(alias, name)) {
      return family;
    }
  }
  return name;
}

/**
 * @brief True for an alias that includes the family, such as "Steel/4140"
 */
bool HasFamily(std::string_view alias) {
  return alias.find('/') != std::string_view::npos;
}

bool HasAlias(const Material& material, std::string_view grade) {
  return std::any_of(material.aliases.begin(), material.aliases.end(),
                     [grade](std::string_view alias) {
                       return !HasFamily(alias) && base::SameName(alias, grade);
                     });
}

/**
 * @brief How well a normalized word fits a material: 0 is the whole name, 1 the
 * start of a name, 2 a part of it, 3 the family and 4 nothing
 */
int Rank(const Material& material, const std::string& word) {
  int rank = 4;
  const auto compare = [&rank, &word](std::string_view text) {
    const auto name = base::NormalizeName(text);
    if (const auto position = name.find(word); position != std::string::npos) {
      rank = std::min(rank, name == word ? 0 : position == 0 ? 1 : 2);
    }
  };
  compare(material.grade);
  for (const auto& alias : material.aliases) {
    if (!HasFamily(alias)) {
      compare(alias);
    }
  }
  if (rank < 4) {
    return rank;
  }
  if (base::NormalizeName(material.family).find(word) != std::string::npos) {
    return 3;
  }
  for (const auto& [alias, family] : kFamilyAliases) {
    if (family == material.family &&
        base::NormalizeName(alias).find(word) != std::string::npos) {
      return 3;
    }
  }
  return 4;
}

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
    material.aliases = row.aliases;
    if (row.glass_transition) {
      material.glass_transition =
          units::temperature::kelvin_t{*row.glass_transition};
    }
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

std::vector<Material> MaterialsInFamily(std::string_view name) {
  const auto family = ResolveFamily(name);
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

const Material& FindMaterial(std::string_view family_name,
                             std::string_view grade) {
  const auto family = ResolveFamily(family_name);
  bool family_found = false;
  const Material* match = nullptr;
  for (const auto& material : Materials()) {
    if (base::SameName(material.family, family)) {
      family_found = true;
      // The name of a grade comes before the alias of another one
      if (base::SameName(material.grade, grade)) {
        return material;
      }
      if (match == nullptr && HasAlias(material, grade)) {
        match = &material;
      }
    }
  }
  if (match != nullptr) {
    return *match;
  }
  if (!family_found) {
    throw std::invalid_argument("Unknown material: " +
                                std::string(family_name));
  }
  const auto full_name = std::string(family) + "/" + std::string(grade);
  for (const auto& material : Materials()) {
    for (const auto& alias : material.aliases) {
      if (HasFamily(alias) && base::SameName(alias, full_name)) {
        return material;
      }
    }
  }
  throw std::invalid_argument("Unknown grade for " + std::string(family) +
                              ": " + std::string(grade));
}

std::vector<const Material*> SearchMaterials(std::string_view text) {
  std::vector<std::string> words;
  std::istringstream stream{std::string(text)};
  for (std::string word; stream >> word;) {
    if (word = base::NormalizeName(word); !word.empty()) {
      words.push_back(word);
    }
  }
  if (words.empty()) {
    return {};
  }
  const auto phrase = base::NormalizeName(text);
  std::vector<std::pair<int, const Material*>> matches;
  bool any_name = false;
  for (const auto& material : Materials()) {
    int sum = 0;
    int worst = 0;
    int best = 4;
    for (const auto& word : words) {
      const int rank = Rank(material, word);
      sum += rank;
      worst = std::max(worst, rank);
      best = std::min(best, rank);
    }
    if (Rank(material, phrase) == 0) {
      sum = worst = best = 0;
    }
    if (worst < 4) {
      any_name = any_name || best < 3;
      // Mark matches of the family alone, "pla" shouldn't find all plastics
      matches.emplace_back(best < 3 ? sum : -1, &material);
    }
  }
  std::vector<const Material*> materials;
  std::stable_sort(
      matches.begin(), matches.end(),
      [](const auto& a, const auto& b) { return a.first < b.first; });
  for (const auto& [rank, material] : matches) {
    if (rank >= 0 || !any_name) {
      materials.push_back(material);
    }
  }
  return materials;
}

bool IsPrintable(const Material& material) {
  return material.family == "Plastic" ||
         material.family == "Reinforced plastic";
}

Material CustomMaterial(units::density::kilograms_per_cubic_meter_t density) {
  if (!std::isfinite(density.to<double>()) || density.to<double>() <= 0) {
    throw std::invalid_argument("Density must be above 0");
  }
  Material material{};
  material.family = "Custom";
  material.density = density;
  return material;
}
} // namespace hexametric::core::materials
