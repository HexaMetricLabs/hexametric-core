/**
 * @file dxf_section_test.cc
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Tests for cross-sections from DXF drawings.
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
 * @license This project is released under the MIT license, see LICENSE.
 */
#include "hexametric/hexametric-core/shapes/dxf_section.h" // for ReadDxfSection

#include <gtest/gtest.h> // for TEST, EXPECT_*

#include <cmath>     // for std::hypot
#include <fstream>   // for std::ofstream
#include <sstream>   // for std::istringstream
#include <stdexcept> // for std::invalid_argument
#include <string>    // for std::string

#include "hexametric/hexametric-core/shapes/shape_types.h" // for CreateShape

namespace hexametric_test::core_test {
using hexametric::core::shapes::ReadDxfSection;
using hexametric::core::shapes::ReadDxfUnit;
using hexametric::core::shapes::Section;
using units::length::meter_t;

constexpr double kPi = 3.14159265358979323846;

/**
 * @brief Write "0 LINE 10 1.5" as DXF, which has one value per line
 */
std::string Lines(const std::string& words) {
  std::istringstream stream(words);
  std::string text;
  std::string word;
  while (stream >> word) {
    text += word + "\r\n";
  }
  return text;
}

std::string Dxf(const std::string& entities, const std::string& header = "") {
  return Lines("0 SECTION 2 HEADER " + header +
               " 0 ENDSEC 0 SECTION 2 ENTITIES " + entities +
               " 0 ENDSEC 0 EOF");
}

std::string Line(double x1, double y1, double x2, double y2) {
  std::ostringstream text;
  text.precision(17);
  text << " 0 LINE 8 0 10 " << x1 << " 20 " << y1 << " 11 " << x2 << " 21 "
       << y2;
  return text.str();
}

std::string Rectangle(double x, double y, double width, double height) {
  return Line(x, y, x + width, y) + Line(x + width, y + height, x + width, y) +
         Line(x, y + height, x, y) + Line(x + width, y + height, x, y + height);
}

Section Read(const std::string& data, double unit = 1) {
  std::istringstream stream(data);
  return ReadDxfSection(stream, meter_t{unit});
}

/**
 * @brief Check the exact values, and that the outline matches them roughly
 */
void ExpectSection(const Section& section, double area, double perimeter) {
  EXPECT_NEAR(section.area.to<double>(), area, area * 1e-9);
  EXPECT_NEAR(section.perimeter.to<double>(), perimeter, perimeter * 1e-9);
  double length = 0;
  for (const auto& loop : section.outline) {
    for (std::size_t i = 0; i < loop.size(); ++i) {
      const auto& next = loop[(i + 1) % loop.size()];
      length += std::hypot(next.x - loop[i].x, next.y - loop[i].y);
    }
  }
  EXPECT_NEAR(length, perimeter, perimeter * 1e-3);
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

TEST(DxfSectionTest, ConnectsLinesInAnyOrder) {
  ExpectSection(Read(Dxf(Rectangle(5, 5, 4, 3))), 12, 14);
}

TEST(DxfSectionTest, SubtractsHolesButNotIslands) {
  ExpectSection(Read(Dxf(Rectangle(0, 0, 10, 10) + Rectangle(1, 1, 8, 8) +
                         Rectangle(2, 2, 2, 2) + " 0 CIRCLE 10 20 20 5 40 1")),
                100 - 64 + 4 + kPi, 40 + 32 + 8 + 2 * kPi);
}

TEST(DxfSectionTest, ReadsArcs) {
  // Slot of two lines and two half circles, one of them across 0 degrees
  ExpectSection(Read(Dxf(Line(0, 1, 5, 1) + Line(0, -1, 5, -1) +
                         " 0 ARC 10 5 20 0 40 1 50 270 51 90"
                         " 0 ARC 10 0 20 0 40 1 50 90 51 270")),
                10 + kPi, 10 + 2 * kPi);
  // Half circle that is cut out of a rectangle
  ExpectSection(
      Read(Dxf(Line(0, 0, 4, 0) + Line(4, 0, 4, 2) + Line(4, 2, 3, 2) +
               Line(1, 2, 0, 2) + Line(0, 2, 0, 0) +
               " 0 ARC 10 2 20 2 40 1 50 180 51 360")),
      8 - kPi / 2, 10 + kPi);
}

TEST(DxfSectionTest, ReadsArcsSeenFromBelow) {
  // The arc is mirrored: center 5, 0 and on the right side of the slot
  ExpectSection(Read(Dxf(Line(0, 1, 5, 1) + Line(0, -1, 5, -1) +
                         " 0 ARC 10 -5 20 0 40 1 50 90 51 270 230 -1"
                         " 0 ARC 10 0 20 0 40 1 50 90 51 270")),
                10 + kPi, 10 + 2 * kPi);
}

TEST(DxfSectionTest, ReadsPolylines) {
  // Bulge 1 is a half circle, tan(90 / 4) is a rounded corner
  const std::string slot =
      " 0 LWPOLYLINE 90 4 70 1 10 0 20 0 10 5 20 0 42 1 10 5 20 2 10 0 20 2"
      " 42 1";
  ExpectSection(Read(Dxf(slot)), 10 + kPi, 10 + 2 * kPi);
  ExpectSection(Read(Dxf(slot + " 210 0 220 0 230 -1")), 10 + kPi,
                10 + 2 * kPi);
  ExpectSection(Read(Dxf(" 0 POLYLINE 66 1 70 1"
                         " 0 VERTEX 10 0 20 0 0 VERTEX 10 2 20 0"
                         " 0 VERTEX 10 2 20 1 42 0.41421356237309503"
                         " 0 VERTEX 10 1 20 2 0 VERTEX 10 0 20 2 0 SEQEND")),
                3 + kPi / 4, 6 + kPi / 2);
  // Open polyline that is closed by a line, bulge to the inside
  ExpectSection(Read(Dxf(" 0 LWPOLYLINE 90 4 70 0 10 0 20 0 10 4 20 0 10 4 20 3"
                         " 42 -1 10 0 20 3" +
                         Line(0, 3, 0, 0))),
                12 - 2 * kPi, 10 + 2 * kPi);
}

TEST(DxfSectionTest, ReadsEllipses) {
  const auto whole =
      Read(Dxf(" 0 ELLIPSE 10 1 20 1 11 0 21 3 40 0.5 41 0 42 6.283185307"));
  const auto shape = hexametric::core::shapes::CreateShape(
      "Ellipse", {meter_t{6}, meter_t{3}, meter_t{1}});
  ExpectSection(whole, 4.5 * kPi, shape->GetSection().perimeter.to<double>());
  // Upper half
  ExpectSection(Read(Dxf(" 0 ELLIPSE 10 0 20 0 11 2 21 0 40 0.5 41 0 42 "
                         "3.14159265358979 230 1" +
                         Line(-2, 0, 2, 0))),
                kPi, 4 + 9.688448220547675 / 2);
  // Lower half, because it is seen from below
  ExpectSection(
      Read(Dxf(" 0 ELLIPSE 10 0 20 0 11 2 21 0 40 0.5 41 0 42 "
               "3.14159265358979 230 -1" +
               Line(-2, 0, -2, 1) + Line(-2, 1, 2, 1) + Line(2, 1, 2, 0))),
      4 + kPi, 6 + 9.688448220547675 / 2);
}

TEST(DxfSectionTest, UsesUnitOfTheDrawing) {
  const auto square = Rectangle(0, 0, 1, 1);
  EXPECT_NEAR(Read(Dxf(square), 0.01).area.to<double>(), 1e-4, 1e-15);
  EXPECT_NEAR(Read(Dxf(square, "9 $INSUNITS 70 1"), 0.01).area.to<double>(),
              6.4516e-4, 1e-15);
  EXPECT_NEAR(Read(Dxf(square, "9 $INSUNITS 70 0"), 0.01).area.to<double>(),
              1e-4, 1e-15);
  ExpectError(Dxf(square, "9 $INSUNITS 70 3"), "unsupported unit");
}

TEST(DxfSectionTest, ReadsUnitOfTheDrawing) {
  const auto file = testing::TempDir() + "hexametric_unit_test.dxf";
  const auto read_unit = [&file](const std::string& header) {
    std::ofstream(file, std::ios::binary) << Dxf(Rectangle(0, 0, 1, 1), header);
    return ReadDxfUnit(file);
  };
  const auto inch = read_unit("9 $INSUNITS 70 1");
  ASSERT_TRUE(inch.has_value());
  EXPECT_NEAR(inch->to<double>(), 0.0254, 1e-12);
  EXPECT_FALSE(read_unit("9 $INSUNITS 70 0").has_value());
  EXPECT_FALSE(read_unit("").has_value());
  EXPECT_THROW(read_unit("9 $INSUNITS 70 3"), std::invalid_argument);
}

TEST(DxfSectionTest, IgnoresNotesAndSmallGaps) {
  ExpectSection(Read(Dxf(" 0 TEXT 10 50 20 50 1 Hello 0 POINT 10 9 20 9"
                         " 0 LINE 8 Defpoints 10 0 20 0 11 9 21 9"
                         " 0 LINE 67 1 10 0 20 0 11 9 21 9"
                         " 0 LINE 10 1 20 1 11 1 21 1" +
                         Rectangle(0, 0, 4, 3))),
                12, 14);
  const auto section = Read(Dxf(Line(0, 0, 4, 0) + Line(4, 0.00001, 4, 3) +
                                Line(4, 3, 0, 3) + Line(0, 3, 0, 0)));
  EXPECT_NEAR(section.area.to<double>(), 12, 1e-4);
}

TEST(DxfSectionTest, StaysExactFarFromOrigin) {
  const auto section = Read(Dxf(Rectangle(1e6, 1e6, 4, 3) +
                                " 0 CIRCLE 10 1000002 20 1000001 40 1"
                                " 0 CIRCLE 10 1000010 20 1000001 40 1"));
  // The first circle is a hole and the second one is a part of the same size
  EXPECT_NEAR(section.area.to<double>(), 12, 1e-7);
}

TEST(DxfSectionTest, ExplainsInvalidDrawings) {
  ExpectError("", "complete DXF file");
  ExpectError("hello\nworld\n", "invalid number");
  ExpectError("AutoCAD Binary DXF\r\n\x1a", "binary");
  ExpectError(Lines("0 SECTION 2 ENTITIES" + Rectangle(0, 0, 1, 1)),
              "complete DXF file");
  ExpectError(Dxf(""), "no outline");
  ExpectError(Dxf(Line(0, 0, 1, 0) + Line(1, 0, 1, 1)), "open at");
  ExpectError(Dxf(Rectangle(0, 0, 1, 1) + Line(0, 0, 1, 1)),
              "more than two lines");
  ExpectError(Dxf(Rectangle(0, 0, 2, 2) + Rectangle(1, 1, 2, 2)), "cross");
  ExpectError(Dxf(Rectangle(0, 1, 3, 1) + Rectangle(1, 0, 1, 3)), "cross");
  ExpectError(Dxf(Line(0, 0, 1, 1) + Line(1, 1, 1, 0) + Line(1, 0, 0, 1) +
                  Line(0, 1, 0, 0)),
              "cross");
  ExpectError(Dxf(" 0 CIRCLE 10 0 20 0 40 1 0 CIRCLE 10 0 20 0 40 1"),
              "drawn twice");
  // The same circle again, made of two arcs
  ExpectError(Dxf(" 0 CIRCLE 10 0 20 0 40 1 0 ARC 10 0 20 0 40 1 50 90 51 270"
                  " 0 ARC 10 0 20 0 40 1 50 270 51 90"),
              "drawn twice");
  ExpectError(Dxf(" 0 SPLINE 10 0 20 0"), "SPLINE isn't supported");
  ExpectError(Dxf(" 0 INSERT 2 part 10 0 20 0"), "explode");
  ExpectError(Dxf(" 0 CIRCLE 10 0 20 0"), "group 40");
  ExpectError(Dxf(" 0 CIRCLE 10 0 20 0 40 0"), "radius");
  ExpectError(Dxf(" 0 CIRCLE 10 0 20 0 40 1 210 1 220 0 230 0"), "XY plane");
  ExpectError(Dxf(" 0 CIRCLE 10 0 20 0 40 inf"), "invalid number");
  ExpectError(Dxf(" 0 POLYLINE 70 1 0 VERTEX 10 0 20 0"), "no end");
  EXPECT_THROW(ReadDxfSection(std::filesystem::path("no such file.dxf")),
               std::invalid_argument);
}
} // namespace hexametric_test::core_test
