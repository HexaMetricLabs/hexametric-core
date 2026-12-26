/**
 * @file stl_shape_test.cc
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Tests for shapes from STL files.
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
 * @license This project is released under the MIT license, see LICENSE.
 */
#include "hexametric/hexametric-core/shapes/stl_shape.h" // for StlShape

#include <gtest/gtest.h> // for TEST, EXPECT_*

#include <array>     // for std::array
#include <cstdint>   // for std::uint32_t
#include <cstring>   // for std::memcpy
#include <sstream>   // for std::stringstream
#include <stdexcept> // for std::invalid_argument
#include <string>    // for std::string
#include <vector>    // for std::vector

namespace hexametric_test::core_test {
using hexametric::core::shapes::StlShape;
using units::length::meter_t;
using Triangle = std::array<std::array<float, 3>, 3>;

/**
 * @brief A box with all faces pointing outwards, or inwards if inverted
 */
std::vector<Triangle> Box(float x, float y, float z, float offset = 0,
                          bool inverted = false) {
  constexpr int kFaces[12][3] = {{0, 2, 1}, {0, 3, 2}, {4, 5, 6}, {4, 6, 7},
                                 {0, 1, 5}, {0, 5, 4}, {1, 2, 6}, {1, 6, 5},
                                 {2, 3, 7}, {2, 7, 6}, {3, 0, 4}, {3, 4, 7}};
  const float corners[8][3] = {{0, 0, 0}, {x, 0, 0}, {x, y, 0}, {0, y, 0},
                               {0, 0, z}, {x, 0, z}, {x, y, z}, {0, y, z}};
  std::vector<Triangle> triangles;
  for (const auto& face : kFaces) {
    Triangle triangle{};
    for (int i = 0; i < 3; ++i) {
      for (int axis = 0; axis < 3; ++axis) {
        triangle[inverted ? 2 - i : i][axis] = corners[face[i]][axis] + offset;
      }
    }
    triangles.push_back(triangle);
  }
  return triangles;
}

std::string Text(const std::vector<Triangle>& triangles) {
  std::ostringstream text;
  text << "solid vertex 1 2 3\r\n";
  for (const auto& triangle : triangles) {
    text << " facet normal 0 0 0\r\n  outer loop\r\n";
    for (const auto& vertex : triangle) {
      text << "   vertex " << std::scientific << std::showpos << vertex[0]
           << ' ' << vertex[1] << ' ' << vertex[2] << "\r\n";
    }
    text << "  endloop\r\n endfacet\r\n";
  }
  text << "endsolid\r\n";
  return text.str();
}

std::string Binary(const std::vector<Triangle>& triangles) {
  std::string data = "solid made by a program that starts binary files so";
  data.resize(80);
  const auto count = static_cast<std::uint32_t>(triangles.size());
  data.append(reinterpret_cast<const char*>(&count), 4);
  for (const auto& triangle : triangles) {
    data.append(12, '\0');
    data.append(reinterpret_cast<const char*>(triangle.data()), 36);
    data.append(2, '\0');
  }
  return data;
}

StlShape Read(const std::string& data, double unit = 1e-3) {
  std::istringstream stream(data);
  return StlShape(stream, meter_t{unit});
}

void ExpectError(const std::string& data, const std::string& message) {
  try {
    Read(data);
    ADD_FAILURE() << "No error, expected: " << message;
  } catch (const std::invalid_argument& error) {
    EXPECT_NE(std::string(error.what()).find(message), std::string::npos)
        << error.what();
  }
}

TEST(StlShapeTest, ReadsTextAndBinary) {
  for (const auto& data : {Text(Box(10, 20, 30)), Binary(Box(10, 20, 30))}) {
    const auto shape = Read(data);
    EXPECT_NEAR(shape.GetVolume().to<double>(), 6e-6, 1e-15);
    EXPECT_NEAR(shape.GetSurfaceArea().to<double>(), 2.2e-3, 1e-12);
    EXPECT_NEAR(shape.GetSize()[0].to<double>(), 0.01, 1e-12);
    EXPECT_NEAR(shape.GetSize()[1].to<double>(), 0.02, 1e-12);
    EXPECT_NEAR(shape.GetSize()[2].to<double>(), 0.03, 1e-12);
    EXPECT_FALSE(shape.GetSectionArea().has_value());
  }
}

TEST(StlShapeTest, UsesUnit) {
  EXPECT_NEAR(Read(Binary(Box(1, 1, 1)), 0.0254).GetVolume().to<double>(),
              1.6387064e-5, 1e-15);
}

TEST(StlShapeTest, SubtractsCavity) {
  auto triangles = Box(10, 10, 10);
  for (const auto& triangle : Box(4, 4, 4, 3, true)) {
    triangles.push_back(triangle);
  }
  const auto shape = Read(Binary(triangles));
  EXPECT_NEAR(shape.GetVolume().to<double>(), 936e-9, 1e-15);
  EXPECT_NEAR(shape.GetSurfaceArea().to<double>(), 696e-6, 1e-12);
}

TEST(StlShapeTest, WorksInvertedAndFarFromOrigin) {
  EXPECT_NEAR(Read(Binary(Box(10, 20, 30, 0, true))).GetVolume().to<double>(),
              6e-6, 1e-15);
  EXPECT_NEAR(Read(Binary(Box(10, 20, 30, 100000))).GetVolume().to<double>(),
              6e-6, 1e-15);
}

TEST(StlShapeTest, RejectsInvalidFiles) {
  auto open = Box(1, 1, 1);
  open.pop_back();
  ExpectError(Binary(open), "isn't closed");
  auto flipped = Box(1, 1, 1);
  std::swap(flipped[0][0], flipped[0][1]);
  ExpectError(Text(flipped), "isn't closed");
  ExpectError(Binary(Box(1, 1, 0)), "no volume");
  ExpectError("", "complete STL file");
  ExpectError("something else", "complete STL file");
  ExpectError(Binary({}), "complete STL file");
  const auto binary = Binary(Box(1, 1, 1));
  ExpectError(binary.substr(0, binary.size() - 7), "complete STL file");
  ExpectError("solid\nvertex 1 2\n", "invalid vertex");
  ExpectError("solid\nvertex 1 2 x\n", "invalid vertex");
  ExpectError("solid\nvertex 1 2 nan\nvertex 1 2 3\nvertex 1 2 4\n",
              "invalid vertex");
  ExpectError("solid\nvertex 1 2 3\nendfacet\n", "3 corners");
  EXPECT_THROW(Read(binary, 0), std::invalid_argument);
  EXPECT_THROW(StlShape(std::filesystem::path("no such file.stl")),
               std::invalid_argument);
  EXPECT_THROW(StlShape(std::filesystem::temp_directory_path()),
               std::invalid_argument);
}
} // namespace hexametric_test::core_test
