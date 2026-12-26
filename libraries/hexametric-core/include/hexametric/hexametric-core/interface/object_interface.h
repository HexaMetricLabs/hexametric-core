/**
 * @file object_interface.h
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief A shape made of a material.
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
 * @license This project is released under the MIT license, see LICENSE.
 */
#ifndef HEXAMETRIC_CORE_INTERFACE_OBJECT_INTERFACE_H_
#define HEXAMETRIC_CORE_INTERFACE_OBJECT_INTERFACE_H_
#include <optional> // for std::optional

#include "hexametric/hexametric-core/materials/material.h" // for Material
#include "hexametric/hexametric-core/shapes/shape.h"       // for Shape
#include "hexametric/third_party/units/units.h"            // for units::*

namespace hexametric::core::interface {
using kilograms_per_meter_t =
    units::unit_t<units::compound_unit<units::mass::kilograms,
                                       units::inverse<units::length::meters>>>;

/**
 * @brief How a 3D printer fills a part
 */
struct PrintSettings {
  // ! Filled part of the volume inside of the shell, from 0 to 1.
  double infill{1};
  // ! Thickness of the solid walls, top and bottom.
  units::length::meter_t shell{1.2e-3};
};

/**
 * @brief A shape made of a material
 */
class Object {
 public:
  Object(const shapes::Shape& shape, const materials::Material& material);

  [[nodiscard]] units::mass::kilogram_t GetMass() const { return mass_; }

  /**
   * @brief Mass per length, for shapes with a constant cross-section
   */
  [[nodiscard]] std::optional<kilograms_per_meter_t> GetMassPerLength() const {
    return mass_per_length_;
  }

  /**
   * @brief The length this shape needs to reach a mass, for shapes with a
   * constant cross-section
   *
   * @throws std::invalid_argument if the mass isn't above 0
   */
  [[nodiscard]] std::optional<units::length::meter_t> GetLengthForMass(
      units::mass::kilogram_t mass) const;

  /**
   * @brief Estimated mass if the part is 3D printed, without supports
   *
   * The shell is counted as surface area times thickness. This is exact for
   * thin sheets and a bit too much for small, compact parts, because the shell
   * overlaps at the edges.
   *
   * @throws std::invalid_argument if the infill isn't between 0 and 1, or the
   * shell isn't above 0
   */
  [[nodiscard]] units::mass::kilogram_t GetPrintedMass(
      const PrintSettings& settings) const;

 private:
  units::mass::kilogram_t mass_;
  // ! Mass of a layer on the surface for each meter of its thickness.
  kilograms_per_meter_t surface_mass_;
  std::optional<kilograms_per_meter_t> mass_per_length_;
};
} // namespace hexametric::core::interface
#endif // HEXAMETRIC_CORE_INTERFACE_OBJECT_INTERFACE_H_
