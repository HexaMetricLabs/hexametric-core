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

 private:
  units::mass::kilogram_t mass_;
  std::optional<kilograms_per_meter_t> mass_per_length_;
};
} // namespace hexametric::core::interface
#endif // HEXAMETRIC_CORE_INTERFACE_OBJECT_INTERFACE_H_
