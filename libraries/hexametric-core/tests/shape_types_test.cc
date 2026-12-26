/**
 * @file shape_types_test.cc
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Tests for the shapes with dimensions.
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
 * @license This project is released under the MIT license, see LICENSE.
 */
#include "hexametric/hexametric-core/shapes/shape_types.h" // for ShapeType

#include <gtest/gtest.h> // for TEST, EXPECT_*

#include <cmath>     // for std::hypot
#include <limits>    // for std::numeric_limits
#include <stdexcept> // for std::invalid_argument
#include <string>    // for std::string

namespace hexametric::core::shapes {
namespace {
std::unique_ptr<ExtrudedShape> Create(const char* name,
                                      const std::vector<double>& meters) {
  std::vector<units::length::meter_t> dimensions;
  for (const double value : meters) {
    dimensions.emplace_back(value);
  }
  return CreateShape(name, dimensions);
}

struct Case {
  const char* name;
  std::vector<double> dimensions;
  double volume;
  double surface_area;
};
} // namespace

TEST(ShapeTypesTest, MatchesHandCalculatedValues) {
  const std::vector<Case> cases{
      // 1 * (5 + 4 - 1) = 8, edges 2 * (5 + 4) = 18
      {"Angle", {5, 4, 1, 10}, 80, 196},
      // 2 flanges 6 * 1 and a web 8 * 2 = 28, edges 20 + 24 - 4 = 40
      {"Beam", {10, 6, 2, 1, 10}, 280, 456},
      {"Channel", {10, 6, 2, 1, 10}, 280, 456},
      // pi * 4 * 10, 2 * pi * 2 * (2 + 10)
      {"Cylinder", {2, 10}, 125.66370614, 150.79644737},
      // pi * 2 * 1 * 10, circumference 9.68844822
      {"Ellipse", {4, 2, 10}, 62.83185307, 109.45085281},
      {"Flat bar", {5, 2, 10}, 100, 160},
      // sqrt(3) / 2 * 4 = 3.46410162, edges 2 * sqrt(3) * 2 = 6.92820323
      {"Hexagon bar", {2, 10}, 34.64101615, 76.21023553},
      // 2 * (sqrt(2) - 1) * 4 = 3.31370850, edges 6.62741700
      {"Octagon bar", {2, 10}, 33.13708499, 72.90158698},
      // pi * (25 - 16) = 28.27433388, edges 2 * pi * (5 + 4) = 56.54866776
      {"Pipe", {10, 1, 10}, 282.74333882, 622.03534541},
      // 10 * 6 - 8 * 4 = 28, edges 32 + 24 = 56
      {"Rectangular tube", {10, 6, 1, 10}, 280, 616},
      {"Sheet", {5, 0.1, 10}, 5, 103},
      {"Square bar", {3, 10}, 90, 138},
      // 10^2 - 8^2 = 36, edges 40 + 32 = 72
      {"Square tube", {10, 1, 10}, 360, 792},
      // flange 6 * 1 and web 9 * 2 = 24, edges 2 * (10 + 6) = 32
      {"T bar", {10, 6, 2, 1, 10}, 240, 368},
  };
  EXPECT_EQ(cases.size(), ShapeTypes().size());
  for (const auto& test : cases) {
    SCOPED_TRACE(test.name);
    const auto shape = Create(test.name, test.dimensions);
    EXPECT_NEAR(shape->GetVolume().to<double>(), test.volume, 1e-7);
    EXPECT_NEAR(shape->GetSurfaceArea().to<double>(), test.surface_area, 1e-7);
  }
}

// The outline is made independently of the formulas, so it checks them
TEST(ShapeTypesTest, OutlineMatchesFormulas) {
  for (const auto& type : ShapeTypes()) {
    SCOPED_TRACE(std::string(type.name));
    std::vector<units::length::meter_t> dimensions;
    for (const auto& dimension : type.dimensions) {
      dimensions.push_back(dimension.default_value);
    }
    EXPECT_EQ(type.dimensions.back().name, "Length");
    const auto section = CreateShape(type, dimensions)->GetSection();
    double area = 0;
    double perimeter = 0;
    for (std::size_t loop = 0; loop < section.outline.size(); ++loop) {
      const auto& points = section.outline[loop];
      double loop_area = 0;
      for (std::size_t i = 0; i < points.size(); ++i) {
        const auto& a = points[i];
        const auto& b = points[(i + 1) % points.size()];
        loop_area += (a.x * b.y - b.x * a.y) / 2;
        perimeter += std::hypot(b.x - a.x, b.y - a.y);
      }
      EXPECT_GT(loop_area, 0);
      area += loop == 0 ? loop_area : -loop_area;
    }
    EXPECT_NEAR(area / section.area.to<double>(), 1, 2e-3);
    EXPECT_NEAR(perimeter / section.perimeter.to<double>(), 1, 2e-3);
  }
}

TEST(ShapeTypesTest, RejectsInvalidDimensions) {
  for (const auto& type : ShapeTypes()) {
    SCOPED_TRACE(std::string(type.name));
    for (std::size_t i = 0; i < type.dimensions.size(); ++i) {
      for (const double value :
           {0.0, -1.0, std::numeric_limits<double>::quiet_NaN(),
            std::numeric_limits<double>::infinity()}) {
        std::vector<units::length::meter_t> dimensions;
        for (const auto& dimension : type.dimensions) {
          dimensions.push_back(dimension.default_value);
        }
        dimensions[i] = units::length::meter_t{value};
        EXPECT_THROW(CreateShape(type, dimensions), std::invalid_argument);
      }
    }
    EXPECT_THROW(CreateShape(type, {}), std::invalid_argument);
  }
}

TEST(ShapeTypesTest, RejectsImpossibleShapes) {
  EXPECT_THROW(Create("Angle", {5, 4, 4, 1}), std::invalid_argument);
  EXPECT_THROW(Create("Beam", {10, 6, 6, 1, 1}), std::invalid_argument);
  EXPECT_THROW(Create("Beam", {10, 6, 2, 5, 1}), std::invalid_argument);
  EXPECT_THROW(Create("Channel", {10, 6, 2, 5, 1}), std::invalid_argument);
  EXPECT_THROW(Create("Pipe", {10, 5, 1}), std::invalid_argument);
  EXPECT_THROW(Create("Rectangular tube", {10, 6, 3, 1}),
               std::invalid_argument);
  EXPECT_THROW(Create("Square tube", {10, 5, 1}), std::invalid_argument);
  EXPECT_THROW(Create("T bar", {10, 6, 2, 10, 1}), std::invalid_argument);
}

TEST(ShapeTypesTest, FindsNamesInAnySpelling) {
  EXPECT_EQ(FindShapeType("square-tube").name, "Square tube");
  EXPECT_EQ(FindShapeType("SquareTube").name, "Square tube");
  EXPECT_THROW(FindShapeType("blob"), std::invalid_argument);
}
} // namespace hexametric::core::shapes
