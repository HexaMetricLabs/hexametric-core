/**
 * @file extruded_shape.cc
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Shapes with a constant cross-section.
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
 * @license This project is released under the MIT license, see LICENSE.
 */
#include "hexametric/hexametric-core/shapes/extruded_shape.h" // for ExtrudedShape

#include <cmath>     // for std::isfinite
#include <stdexcept> // for std::invalid_argument
#include <utility>   // for std::move

namespace hexametric::core::shapes {
ExtrudedShape::ExtrudedShape(Section section, units::length::meter_t length)
    : section_(std::move(section)), length_(length) {
  const auto valid = [](double value) {
    return std::isfinite(value) && value > 0;
  };
  if (!valid(length_.to<double>())) {
    throw std::invalid_argument("Length must be above 0");
  }
  if (!valid(section_.area.to<double>()) ||
      !valid(section_.perimeter.to<double>())) {
    throw std::invalid_argument("The cross-section has no area");
  }
}

units::volume::cubic_meter_t ExtrudedShape::GetVolume() const {
  return section_.area * length_;
}

units::area::square_meter_t ExtrudedShape::GetSurfaceArea() const {
  return section_.perimeter * length_ + 2 * section_.area;
}

std::optional<units::area::square_meter_t> ExtrudedShape::GetSectionArea()
    const {
  return section_.area;
}
} // namespace hexametric::core::shapes
