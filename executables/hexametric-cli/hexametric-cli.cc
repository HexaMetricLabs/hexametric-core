/**
 * @file hexametric-cli.cc
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Command line application to calculate the properties of a part.
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
 * @license This project is released under the MIT license, see LICENSE.
 */
#include <cctype>     // for std::tolower
#include <charconv>   // for std::from_chars
#include <cmath>      // for std::pow, std::round
#include <exception>  // for std::exception
#include <filesystem> // for std::filesystem::path
#include <iomanip>    // for std::setw
#include <iostream>   // for std::cout, std::cerr
#include <map>        // for std::map
#include <memory>     // for std::unique_ptr
#include <optional>   // for std::optional
#include <sstream>    // for std::ostringstream
#include <stdexcept>  // for std::invalid_argument
#include <string>     // for std::string
#include <vector>     // for std::vector

#include "hexametric/hexametric-base/names.h"           // for NormalizeName
#include "hexametric/hexametric-cli/software_version.h" // for GetVersion
#include "hexametric/hexametric-core/interface/object_interface.h" // for Object
#include "hexametric/hexametric-core/materials/material.h" // for FindMaterial
#include "hexametric/hexametric-core/shapes/shapes.hh"     // for CreateShape
#include "hexametric/third_party/units/units.h"            // for units::*

namespace {
namespace base = hexametric::base;
namespace materials = hexametric::core::materials;
namespace shapes = hexametric::core::shapes;
using hexametric::core::interface::Object;
using hexametric::core::interface::PrintSettings;
using units::length::meter_t;

constexpr auto kUsage =
    R"(Calculate the mass of a part from its shape and material.

Usage:
  hexametric-cli --shape NAME --DIMENSION VALUE... --material NAME --grade NAME
  hexametric-cli --file PART.stl --material NAME --grade NAME
  hexametric-cli --file SECTION.dxf --thickness VALUE --material NAME --grade NAME
  hexametric-cli --list

Options:
  --shape NAME        Shape, see --list
  --DIMENSION VALUE   Dimension of the shape, see --list
  --file PATH         Closed 3D model (.stl), or the outline of a cross-section
                      (.dxf, holes are cut out) that needs a --thickness
  --material NAME     Material, see --list
  --grade NAME        Grade of the material, see --list. UNS and EN numbers and
                      common names work too
  --density N         Density in kg/m^3, instead of --material and --grade
  --unit UNIT         Unit of all lengths: mm (default), cm, m or in. A unit that
                      is stored in a DXF file comes first
  --price-per-g N     Calculate the cost. Also --price-per-kg or --price-per-ozt
                      (troy ounce). For gold, silver, platinum and palladium,
                      this is the price of the pure metal
  --infill PERCENT    Estimate the mass of a 3D printed plastic part, without
                      supports
  --shell VALUE       Thickness of the solid walls, top and bottom of a 3D
                      printed part, 1.2 mm by default
  --target-mass KG    Calculate the length that gives this mass
  --list              Show all shapes with their dimensions, and all materials
  --version           Show the version
  --help              Show this help

Example:
  hexametric-cli --shape pipe --outer-diameter 50 --wall 3 --length 1000 \
                 --material aluminium --grade 6061
)";

/**
 * @brief The options from the command line, by normalized name
 */
using Options = std::map<std::string, std::string>;

struct LengthUnit {
  std::string name;
  double meters;
  // ! Areas and volumes use this unit.
  std::string large_name;
  double large_meters;
};

LengthUnit FindUnit(const std::string& name) {
  for (const auto& unit :
       {LengthUnit{"mm", 1e-3, "cm", 1e-2}, LengthUnit{"cm", 1e-2, "cm", 1e-2},
        LengthUnit{"m", 1, "m", 1}, LengthUnit{"in", 0.0254, "in", 0.0254}}) {
    if (unit.name == name) {
      return unit;
    }
  }
  throw std::invalid_argument("Unknown unit: " + name +
                              ". Use mm, cm, m or in");
}

/**
 * @brief Turn "Outer diameter" into "outer-diameter"
 */
std::string OptionName(std::string_view name) {
  std::string option;
  for (const char c : name) {
    option += c == ' ' ? '-' : static_cast<char>(std::tolower(c));
  }
  return option;
}

Options ParseOptions(int argc, char** argv) {
  Options options;
  for (int i = 1; i < argc; ++i) {
    std::string name = argv[i];
    if (name.rfind("--", 0) != 0 || name.size() == 2) {
      throw std::invalid_argument("Unexpected argument: " + name);
    }
    std::string value;
    if (const auto position = name.find('='); position != std::string::npos) {
      value = name.substr(position + 1);
      name.resize(position);
    } else if (name != "--list" && name != "--help" && name != "--version") {
      if (++i == argc) {
        throw std::invalid_argument("Missing value for " + name);
      }
      value = argv[i];
    }
    if (!options.emplace(base::NormalizeName(name), value).second) {
      throw std::invalid_argument(name + " is given twice");
    }
  }
  return options;
}

/**
 * @brief Remove an option and return its value
 */
std::string Take(Options& options, const std::string& name) {
  const auto option = options.find(base::NormalizeName(name));
  if (option == options.end()) {
    throw std::invalid_argument("Missing option: --" + name);
  }
  auto value = option->second;
  options.erase(option);
  return value;
}

bool Has(const Options& options, const std::string& name) {
  return options.count(base::NormalizeName(name)) != 0;
}

double TakeNumber(Options& options, const std::string& name) {
  const auto text = Take(options, name);
  double number = 0;
  const auto* end = text.data() + text.size();
  const auto result = std::from_chars(text.data(), end, number);
  if (result.ec != std::errc() || result.ptr != end) {
    throw std::invalid_argument("--" + name + " is not a number: " + text);
  }
  return number;
}

void PrintLists() {
  std::cout << "Shapes\n";
  for (const auto& type : shapes::ShapeTypes()) {
    std::cout << "  " << std::left << std::setw(14) << OptionName(type.name);
    for (const auto& dimension : type.dimensions) {
      std::cout << " --" << OptionName(dimension.name);
    }
    std::cout << '\n';
  }
  std::cout << "\nMaterials\n";
  for (const auto& family : materials::MaterialFamilies()) {
    std::cout << "  " << OptionName(family) << '\n';
    for (const auto& material : materials::MaterialsInFamily(family)) {
      std::cout << "    " << OptionName(material.grade);
      const char* separator = " (";
      for (const auto& alias : material.aliases) {
        // Names with a family only keep old commands working
        if (alias.find('/') == std::string_view::npos) {
          std::cout << separator << alias;
          separator = ", ";
        }
      }
      std::cout << (*separator == ',' ? ")\n" : "\n");
    }
  }
}

void PrintText(const std::string& name, const std::string& value) {
  std::cout << std::left << std::setw(22) << name << value << '\n';
}

void PrintRow(const std::string& name, double value, const std::string& unit) {
  std::cout << std::left << std::setw(22) << name << std::setprecision(6)
            << value << (unit.empty() ? "" : " ") << unit << '\n';
}

/**
 * @brief Take the price per kg, if there is one
 */
std::optional<double> TakePrice(Options& options) {
  std::optional<double> price;
  for (const auto& [name, kilograms] :
       {std::pair{"price-per-kg", 1.0}, std::pair{"price-per-g", 1e-3},
        std::pair{"price-per-ozt", 0.0311034768}}) {
    if (!Has(options, name)) {
      continue;
    }
    if (price) {
      throw std::invalid_argument("Use only one price");
    }
    price = TakeNumber(options, name) / kilograms;
    if (!(*price > 0)) {
      throw std::invalid_argument("The price must be above 0");
    }
  }
  return price;
}

/**
 * @brief Print the content of pure metal and the cost
 */
void PrintCost(double mass, const materials::Material& material,
               std::optional<double> price) {
  if (material.fineness) {
    mass *= *material.fineness;
    PrintRow("Pure metal", mass * 1000, "g");
  }
  if (price) {
    std::ostringstream cost;
    cost << std::fixed << std::setprecision(2) << mass * *price;
    PrintText("Cost", cost.str());
  }
}

/**
 * @brief Take the density or the name of the material
 */
materials::Material TakeMaterial(Options& options) {
  if (!Has(options, "density")) {
    const auto family = Take(options, "material");
    return materials::FindMaterial(family, Take(options, "grade"));
  }
  if (Has(options, "material") || Has(options, "grade")) {
    throw std::invalid_argument(
        "Use either --density or --material and --grade, not both");
  }
  return materials::CustomMaterial(units::density::kilograms_per_cubic_meter_t{
      TakeNumber(options, "density")});
}

/**
 * @brief Take the settings for a 3D printed part, if there are any
 */
std::optional<PrintSettings> TakePrintSettings(Options& options,
                                               const LengthUnit& unit) {
  if (!Has(options, "infill")) {
    if (Has(options, "shell")) {
      throw std::invalid_argument("--shell needs --infill");
    }
    return std::nullopt;
  }
  if (Has(options, "target-mass")) {
    throw std::invalid_argument("--target-mass doesn't work with --infill");
  }
  PrintSettings settings;
  settings.infill = TakeNumber(options, "infill") / 100;
  if (Has(options, "shell")) {
    settings.shell = meter_t{TakeNumber(options, "shell") * unit.meters};
  }
  return settings;
}

void PrintPart(const shapes::Shape& shape, const materials::Material& material,
               const LengthUnit& unit, bool only_section) {
  const Object object(shape, material);
  PrintText("Material", std::string(material.family) +
                            (material.grade.empty() ? "" : " ") +
                            std::string(material.grade));
  if (!only_section) {
    PrintRow("Mass", object.GetMass().to<double>(), "kg");
    PrintRow("Volume",
             shape.GetVolume().to<double>() / std::pow(unit.large_meters, 3),
             unit.large_name + "^3");
    PrintRow(
        "Surface area",
        shape.GetSurfaceArea().to<double>() / std::pow(unit.large_meters, 2),
        unit.large_name + "^2");
  }
  if (const auto mass = object.GetMassPerLength()) {
    PrintRow("Mass per meter", mass->to<double>(), "kg/m");
  }
  PrintRow("Density", material.density.to<double>(), "kg/m^3");
  if (material.melting_point) {
    PrintRow("Melting starts at",
             std::round(material.melting_point->to<double>() - 273.15), "C");
  }
  if (material.glass_transition) {
    PrintRow("Glass transition",
             std::round(material.glass_transition->to<double>() - 273.15), "C");
  }
  if (material.poissons_ratio) {
    PrintRow("Poisson's ratio", *material.poissons_ratio, "");
  }
  if (material.elastic_modulus) {
    PrintRow("Elastic modulus", material.elastic_modulus->to<double>() / 1e9,
             "GPa");
  }
  if (material.thermal_conductivity) {
    PrintRow("Thermal conductivity", *material.thermal_conductivity, "W/(m*K)");
  }
}

/**
 * @brief Take the length, or a placeholder if the length is calculated
 */
meter_t TakeLength(Options& options, const LengthUnit& unit, bool find_length) {
  if (!find_length) {
    return meter_t{TakeNumber(options, "length") * unit.meters};
  }
  if (Has(options, "length")) {
    throw std::invalid_argument(
        "Use either --length or --target-mass, not both");
  }
  return meter_t{1.0};
}

std::unique_ptr<shapes::Shape> MakeShape(Options& options,
                                         const LengthUnit& unit,
                                         bool find_length) {
  const auto& type = shapes::FindShapeType(Take(options, "shape"));
  std::vector<meter_t> dimensions;
  for (const auto& dimension : type.dimensions) {
    dimensions.push_back(
        dimension.name == "Length"
            ? TakeLength(options, unit, find_length)
            : meter_t{TakeNumber(options, OptionName(dimension.name)) *
                      unit.meters});
  }
  auto shape = shapes::CreateShape(type, dimensions);
  PrintText("Shape", std::string(type.name));
  return shape;
}

std::unique_ptr<shapes::Shape> ReadShape(Options& options,
                                         const LengthUnit& unit,
                                         bool find_length) {
  if (Has(options, "shape")) {
    throw std::invalid_argument("Use either --shape or --file, not both");
  }
  const std::filesystem::path file = Take(options, "file");
  const auto extension = base::NormalizeName(file.extension().string());
  if (extension == "dxf") {
    // The length of a flat part is its thickness, accept both names
    if (Has(options, "thickness") && !Has(options, "length")) {
      options["length"] = Take(options, "thickness");
    }
    const auto length = TakeLength(options, unit, find_length);
    auto shape = std::make_unique<shapes::ExtrudedShape>(
        shapes::ReadDxfSection(file, meter_t{unit.meters}), length);
    PrintText("Shape", file.filename().string());
    return shape;
  }
  if (extension != "stl") {
    throw std::invalid_argument("The file must be an .stl or a .dxf file");
  }
  if (find_length) {
    throw std::invalid_argument("--target-mass doesn't work with STL files");
  }
  auto shape = std::make_unique<shapes::StlShape>(file, meter_t{unit.meters});
  PrintText("Shape", file.filename().string());
  // Shows if the unit is right
  std::ostringstream size;
  for (const auto& side : shape->GetSize()) {
    size << (size.tellp() > 0 ? " x " : "") << side.to<double>() / unit.meters;
  }
  PrintText("Size", size.str() + " " + unit.name);
  return shape;
}

void Run(Options options) {
  const auto unit =
      FindUnit(Has(options, "unit") ? Take(options, "unit") : "mm");
  const bool find_length = Has(options, "target-mass");
  const double target_mass =
      find_length ? TakeNumber(options, "target-mass") : 0;
  const auto price = TakePrice(options);
  const auto print_settings = TakePrintSettings(options, unit);
  const auto material = TakeMaterial(options);
  if (print_settings && !materials::IsPrintable(material)) {
    throw std::invalid_argument("--infill only works with plastics");
  }

  const auto shape = Has(options, "file")
                         ? ReadShape(options, unit, find_length)
                         : MakeShape(options, unit, find_length);
  if (!options.empty()) {
    throw std::invalid_argument("Unknown option for this shape: --" +
                                options.begin()->first);
  }
  if (find_length) {
    const auto length =
        Object(*shape, material)
            .GetLengthForMass(units::mass::kilogram_t{target_mass});
    PrintRow("Length", length->to<double>() / unit.meters, unit.name);
  }
  PrintPart(*shape, material, unit, find_length);
  double paid_mass = target_mass;
  if (print_settings) {
    paid_mass =
        Object(*shape, material).GetPrintedMass(*print_settings).to<double>();
    PrintRow("Printed mass", paid_mass, "kg");
  } else if (!find_length) {
    paid_mass = Object(*shape, material).GetMass().to<double>();
  }
  PrintCost(paid_mass, material, price);
}
} // namespace

int main(int argc, char** argv) {
  try {
    const auto options = ParseOptions(argc, argv);
    if (options.empty() || Has(options, "help")) {
      std::cout << kUsage;
    } else if (Has(options, "version")) {
      std::cout << hexametric::cli::GetVersion() << '\n';
    } else if (Has(options, "list")) {
      PrintLists();
    } else {
      Run(options);
    }
  } catch (const std::exception& error) {
    std::cerr << "Error: " << error.what() << "\nUse --help for help.\n";
    return 1;
  }
  return 0;
}
