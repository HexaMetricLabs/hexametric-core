/**
 * @file object_test.cc
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Tests for the combination of shape and material.
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
 * @license This project is released under the MIT license, see LICENSE.
 */
#include <gtest/gtest.h> // for TEST, EXPECT_*

#include <cmath>     // for std::nan
#include <stdexcept> // for std::invalid_argument

#include "hexametric/hexametric-core/interface/object_interface.h" // for Object
#include "hexametric/hexametric-core/shapes/shape_types.h" // for CreateShape

namespace hexametric::core::interface {
using units::length::meter_t;
using units::mass::kilogram_t;

TEST(ObjectTest, CalculatesMass) {
  // 0.1 m * 0.1 m * 2 m * 2700 kg/m^3
  const auto shape =
      shapes::CreateShape("Square bar", {meter_t{0.1}, meter_t{2}});
  const Object object(*shape, materials::FindMaterial("Aluminium", "6061"));
  EXPECT_NEAR(object.GetMass().to<double>(), 54, 1e-9);
  ASSERT_TRUE(object.GetMassPerLength());
  EXPECT_NEAR(object.GetMassPerLength()->to<double>(), 27, 1e-9);
}

TEST(ObjectTest, FindsLengthForMass) {
  const auto shape =
      shapes::CreateShape("Square bar", {meter_t{0.1}, meter_t{2}});
  const Object object(*shape, materials::FindMaterial("Aluminium", "6061"));
  EXPECT_NEAR(object.GetLengthForMass(kilogram_t{13.5})->to<double>(), 0.5,
              1e-12);
  EXPECT_THROW(static_cast<void>(object.GetLengthForMass(kilogram_t{0})),
               std::invalid_argument);
}

TEST(ObjectTest, EstimatesPrintedMass) {
  // Cube with sides of 20 mm: 8 cm^3 and 24 cm^2
  const auto shape =
      shapes::CreateShape("Square bar", {meter_t{0.02}, meter_t{0.02}});
  const Object object(*shape, materials::FindMaterial("Plastic", "PLA"));
  const auto mass = [&object](double infill, double shell) {
    return object.GetPrintedMass({infill, meter_t{shell}}).to<double>();
  };
  // 2.4 cm^3 of shell and 20 % of the other 5.6 cm^3
  EXPECT_NEAR(mass(0.2, 1e-3), 3.52e-6 * 1240, 1e-12);
  EXPECT_NEAR(mass(0, 1e-3), 2.4e-6 * 1240, 1e-12);
  EXPECT_NEAR(mass(1, 1e-3), object.GetMass().to<double>(), 1e-12);
  // The shell can't be more than the part
  EXPECT_NEAR(mass(0, 1), object.GetMass().to<double>(), 1e-12);
  for (const double infill : {-0.1, 1.1, std::nan("")}) {
    EXPECT_THROW(mass(infill, 1e-3), std::invalid_argument);
  }
  for (const double shell : {0.0, -1.0, std::nan("")}) {
    EXPECT_THROW(mass(0.2, shell), std::invalid_argument);
  }
}
} // namespace hexametric::core::interface
