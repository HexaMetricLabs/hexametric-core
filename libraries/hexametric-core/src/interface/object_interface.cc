/**
 * @file object_interface.cc
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief A shape made of a material.
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
 * @license This project is released under the MIT license, see LICENSE.
 */
#include "hexametric/hexametric-core/interface/object_interface.h" // for Object

#include <algorithm> // for std::min
#include <cmath>     // for std::isfinite
#include <stdexcept> // for std::invalid_argument

namespace hexametric::core::interface {
Object::Object(const shapes::Shape& shape, const materials::Material& material)
    : mass_(shape.GetVolume() * material.density),
      surface_mass_(shape.GetSurfaceArea() * material.density) {
  if (const auto area = shape.GetSectionArea()) {
    mass_per_length_ = *area * material.density;
  }
}

std::optional<units::length::meter_t> Object::GetLengthForMass(
    units::mass::kilogram_t mass) const {
  if (!std::isfinite(mass.to<double>()) || mass.to<double>() <= 0) {
    throw std::invalid_argument("Mass must be above 0");
  }
  if (!mass_per_length_) {
    return std::nullopt;
  }
  return units::length::meter_t{mass / *mass_per_length_};
}

units::mass::kilogram_t Object::GetPrintedMass(
    const PrintSettings& settings) const {
  if (!(settings.infill >= 0 && settings.infill <= 1)) {
    throw std::invalid_argument("Infill must be between 0 and 100 %");
  }
  const auto shell = settings.shell.to<double>();
  if (!std::isfinite(shell) || shell <= 0) {
    throw std::invalid_argument("Shell must be above 0");
  }
  const units::mass::kilogram_t shell_mass =
      std::min<units::mass::kilogram_t>(mass_, surface_mass_ * settings.shell);
  return shell_mass + (mass_ - shell_mass) * settings.infill;
}
} // namespace hexametric::core::interface
