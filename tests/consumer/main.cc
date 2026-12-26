/**
 * @file main.cc
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Checks that an application can use the installed library.
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
 * @license This project is released under the MIT license, see LICENSE.
 */
#include <iostream> // for std::cout

#include "hexametric/hexametric-core/interface/object_interface.h" // for Object
#include "hexametric/hexametric-core/materials/material.h" // for FindMaterial
#include "hexametric/hexametric-core/shapes/shape_types.h" // for CreateShape
#include "hexametric/third_party/units/units.h"            // for units::*

int main() {
  using units::length::millimeter_t;
  namespace core = hexametric::core;

  const auto shape = core::shapes::CreateShape(
      "Pipe", {millimeter_t{50}, millimeter_t{3}, millimeter_t{1000}});
  const auto& material = core::materials::FindMaterial("Aluminium", "6061");
  const core::interface::Object object(*shape, material);

  std::cout << "Mass: " << object.GetMass() << std::endl;
  // pi * 3 mm * 47 mm * 1 m * 2700 kg/m^3
  const double error = object.GetMass().to<double>() - 1.19600432;
  return error < 1e-6 && error > -1e-6 ? 0 : 1;
}
