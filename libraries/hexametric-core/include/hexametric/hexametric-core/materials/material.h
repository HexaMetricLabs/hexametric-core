/**
 * @file material.h
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Materials and their physical properties.
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
 * @license This project is released under the MIT license, see LICENSE.
 */
#ifndef HEXAMETRIC_CORE_MATERIALS_MATERIAL_H_
#define HEXAMETRIC_CORE_MATERIALS_MATERIAL_H_
#include <optional>    // for std::optional
#include <string_view> // for std::string_view
#include <vector>      // for std::vector

#include "hexametric/third_party/units/units.h" // for units::*

namespace hexametric::core::materials {
/**
 * @brief One material grade
 *
 * Only the density is always known. The other properties are empty if the
 * source doesn't list them.
 */
struct Material {
  std::string_view family;
  std::string_view grade;
  units::density::kilograms_per_cubic_meter_t density;
  // ! Temperature at which melting starts (solidus).
  std::optional<units::temperature::kelvin_t> melting_point;
  std::optional<double> poissons_ratio;
  // ! In W/(m*K), between room temperature and 100 degrees Celsius.
  std::optional<double> thermal_conductivity;
  std::optional<units::pressure::pascal_t> elastic_modulus;
  // ! Where the values come from.
  std::string_view source;
  // ! Part of pure metal by mass, only for precious metals. 18k gold has 0.75.
  std::optional<double> fineness;
  // ! Other names of the grade, such as its UNS or EN number.
  std::vector<std::string_view> aliases;
  // ! Temperature at which a plastic gets soft. Amorphous plastics, such as ABS
  // and PC, have no melting point.
  std::optional<units::temperature::kelvin_t> glass_transition;
};

/**
 * @brief All materials, grouped by family
 */
const std::vector<Material>& Materials();

/**
 * @brief The names of the material families, in the order of Materials()
 */
std::vector<std::string_view> MaterialFamilies();

/**
 * @brief The materials of one family
 *
 * @throws std::invalid_argument if the family is unknown
 */
std::vector<Material> MaterialsInFamily(std::string_view family);

/**
 * @brief Find a material. Case, spaces and punctuation don't matter, and
 * aliases work too.
 *
 * @throws std::invalid_argument if the family or the grade is unknown
 */
const Material& FindMaterial(std::string_view family, std::string_view grade);

/**
 * @brief The materials that have all words of a text in their family, grade or
 * aliases. The best matches come first.
 */
std::vector<const Material*> SearchMaterials(std::string_view text);

/**
 * @brief True for plastics, which can be 3D printed with an infill. Laminates
 * and custom materials are not included.
 */
bool IsPrintable(const Material& material);

/**
 * @brief A material that isn't in the table. Its grade and source are empty.
 *
 * @throws std::invalid_argument if the density isn't above 0
 */
Material CustomMaterial(units::density::kilograms_per_cubic_meter_t density);
} // namespace hexametric::core::materials
#endif // HEXAMETRIC_CORE_MATERIALS_MATERIAL_H_
