/**
 * @file shape_types.cc
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief The shapes that are defined by their dimensions.
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
 * @license This project is released under the MIT license, see LICENSE.
 */
#include "hexametric/hexametric-core/shapes/shape_types.h" // for ShapeType

#include <algorithm> // for std::max, std::min
#include <cmath>     // for std::cos, std::sin, std::sqrt, std::comp_ellint_2
#include <stdexcept> // for std::invalid_argument
#include <string>    // for std::string
#include <utility>   // for std::move

#include "hexametric/hexametric-base/names.h" // for SameName

namespace hexametric::core::shapes {
namespace {
using Values = std::vector<double>;
using Loop = std::vector<Point>;
using units::length::millimeter_t;

constexpr double kPi = 3.14159265358979323846;

void Require(bool condition, const char* message) {
  if (!condition) {
    throw std::invalid_argument(message);
  }
}

Section MakeSection(double area, double perimeter, std::vector<Loop> outline) {
  return {units::area::square_meter_t{area}, units::length::meter_t{perimeter},
          std::move(outline)};
}

Loop Rectangle(double width, double height) {
  const double x = width / 2;
  const double y = height / 2;
  return {{-x, -y}, {x, -y}, {x, y}, {-x, y}};
}

Loop EllipseLoop(double width, double height) {
  constexpr int kPoints = 96;
  Loop loop;
  for (int i = 0; i < kPoints; ++i) {
    const double angle = 2 * kPi * i / kPoints;
    loop.push_back({width / 2 * std::cos(angle), height / 2 * std::sin(angle)});
  }
  return loop;
}

/**
 * @brief Regular polygon with an even number of sides that stands on one side
 */
Section RegularPolygon(int sides, double across_flats) {
  const double inner_radius = across_flats / 2;
  const double half_angle = kPi / sides;
  const double side = 2 * inner_radius * std::tan(half_angle);
  const double outer_radius = inner_radius / std::cos(half_angle);
  Loop loop;
  for (int i = 0; i < sides; ++i) {
    const double angle = -kPi / 2 + half_angle * (2 * i + 1);
    loop.push_back(
        {outer_radius * std::cos(angle), outer_radius * std::sin(angle)});
  }
  return MakeSection(sides * side * inner_radius / 2, sides * side, {loop});
}

Section Angle(const Values& v) {
  const double height = v[0], width = v[1], t = v[2];
  Require(t < height && t < width, "Thickness must be less than both legs");
  const double x = -width / 2, y = -height / 2;
  return MakeSection(t * (height + width - t), 2 * (height + width),
                     {{{x, y},
                       {x + width, y},
                       {x + width, y + t},
                       {x + t, y + t},
                       {x + t, y + height},
                       {x, y + height}}});
}

Section FlatBar(const Values& v) {
  return MakeSection(v[0] * v[1], 2 * (v[0] + v[1]), {Rectangle(v[0], v[1])});
}

Section Beam(const Values& v) {
  const double height = v[0], width = v[1], web = v[2], flange = v[3];
  Require(web < width, "Web must be less than the width");
  Require(2 * flange < height, "Flange must be less than half the height");
  const double x = width / 2, y = height / 2, s = web / 2, f = y - flange;
  return MakeSection(2 * width * flange + (height - 2 * flange) * web,
                     2 * height + 4 * width - 2 * web,
                     {{{-x, -y},
                       {x, -y},
                       {x, -f},
                       {s, -f},
                       {s, f},
                       {x, f},
                       {x, y},
                       {-x, y},
                       {-x, f},
                       {-s, f},
                       {-s, -f},
                       {-x, -f}}});
}

Section Channel(const Values& v) {
  const double height = v[0], width = v[1], web = v[2], flange = v[3];
  Require(web < width, "Web must be less than the width");
  Require(2 * flange < height, "Flange must be less than half the height");
  const double x = width / 2, y = height / 2, s = web - x, f = y - flange;
  return MakeSection(
      2 * width * flange + (height - 2 * flange) * web,
      2 * height + 4 * width - 2 * web,
      {{{-x, -y}, {x, -y}, {x, -f}, {s, -f}, {s, f}, {x, f}, {x, y}, {-x, y}}});
}

Section Cylinder(const Values& v) {
  return MakeSection(kPi * v[0] * v[0], 2 * kPi * v[0],
                     {EllipseLoop(2 * v[0], 2 * v[0])});
}

Section Ellipse(const Values& v) {
  const double a = std::max(v[0], v[1]) / 2;
  const double b = std::min(v[0], v[1]) / 2;
  const double eccentricity = std::sqrt((1 - b / a) * (1 + b / a));
  return MakeSection(kPi * a * b, 4 * a * std::comp_ellint_2(eccentricity),
                     {EllipseLoop(v[0], v[1])});
}

Section HexagonBar(const Values& v) { return RegularPolygon(6, v[0]); }

Section OctagonBar(const Values& v) { return RegularPolygon(8, v[0]); }

Section Pipe(const Values& v) {
  const double outer = v[0], wall = v[1], inner = outer - 2 * wall;
  Require(inner > 0, "Wall must be less than half the outer diameter");
  return MakeSection(kPi * wall * (outer - wall), kPi * (outer + inner),
                     {EllipseLoop(outer, outer), EllipseLoop(inner, inner)});
}

Section RectangularTube(const Values& v) {
  const double width = v[0], height = v[1], wall = v[2];
  const double inner_width = width - 2 * wall;
  const double inner_height = height - 2 * wall;
  Require(inner_width > 0 && inner_height > 0,
          "Wall must be less than half of both sides");
  return MakeSection(
      2 * wall * (width + height - 2 * wall),
      2 * (width + height + inner_width + inner_height),
      {Rectangle(width, height), Rectangle(inner_width, inner_height)});
}

Section SquareBar(const Values& v) {
  return MakeSection(v[0] * v[0], 4 * v[0], {Rectangle(v[0], v[0])});
}

Section SquareTube(const Values& v) {
  const double side = v[0], wall = v[1], inner = side - 2 * wall;
  Require(inner > 0, "Wall must be less than half the side");
  return MakeSection(4 * wall * (side - wall), 4 * (side + inner),
                     {Rectangle(side, side), Rectangle(inner, inner)});
}

Section TBar(const Values& v) {
  const double height = v[0], width = v[1], web = v[2], flange = v[3];
  Require(web < width, "Web must be less than the width");
  Require(flange < height, "Flange must be less than the height");
  const double x = width / 2, y = height / 2, s = web / 2, f = y - flange;
  return MakeSection(
      width * flange + (height - flange) * web, 2 * (height + width),
      {{{-s, -y}, {s, -y}, {s, f}, {x, f}, {x, y}, {-x, y}, {-x, f}, {-s, f}}});
}
} // namespace

const std::vector<ShapeType>& ShapeTypes() {
  static const Dimension kLength{"Length", millimeter_t{200}};
  static const std::vector<ShapeType> kTypes{
      {"Angle",
       {{"Height", millimeter_t{50}},
        {"Width", millimeter_t{50}},
        {"Thickness", millimeter_t{5}},
        kLength},
       Angle},
      {"Beam",
       {{"Height", millimeter_t{100}},
        {"Width", millimeter_t{55}},
        {"Web", millimeter_t{4}},
        {"Flange", millimeter_t{6}},
        kLength},
       Beam},
      {"Channel",
       {{"Height", millimeter_t{100}},
        {"Width", millimeter_t{50}},
        {"Web", millimeter_t{6}},
        {"Flange", millimeter_t{8}},
        kLength},
       Channel},
      {"Cylinder", {{"Radius", millimeter_t{100}}, kLength}, Cylinder},
      {"Ellipse",
       {{"Width", millimeter_t{100}}, {"Height", millimeter_t{60}}, kLength},
       Ellipse},
      {"Flat bar",
       {{"Width", millimeter_t{50}}, {"Height", millimeter_t{10}}, kLength},
       FlatBar},
      {"Hexagon bar",
       {{"Across flats", millimeter_t{30}}, kLength},
       HexagonBar},
      {"Octagon bar",
       {{"Across flats", millimeter_t{30}}, kLength},
       OctagonBar},
      {"Pipe",
       {{"Outer diameter", millimeter_t{50}},
        {"Wall", millimeter_t{3}},
        kLength},
       Pipe},
      {"Rectangular tube",
       {{"Width", millimeter_t{60}},
        {"Height", millimeter_t{40}},
        {"Wall", millimeter_t{3}},
        kLength},
       RectangularTube},
      {"Sheet",
       {{"Width", millimeter_t{100}}, {"Thickness", millimeter_t{2}}, kLength},
       FlatBar},
      {"Square bar", {{"Side", millimeter_t{30}}, kLength}, SquareBar},
      {"Square tube",
       {{"Side", millimeter_t{40}}, {"Wall", millimeter_t{3}}, kLength},
       SquareTube},
      {"T bar",
       {{"Height", millimeter_t{50}},
        {"Width", millimeter_t{50}},
        {"Web", millimeter_t{6}},
        {"Flange", millimeter_t{6}},
        kLength},
       TBar}};
  return kTypes;
}

const ShapeType& FindShapeType(std::string_view name) {
  for (const auto& type : ShapeTypes()) {
    if (base::SameName(type.name, name)) {
      return type;
    }
  }
  throw std::invalid_argument("Unknown shape: " + std::string(name));
}

std::unique_ptr<ExtrudedShape> CreateShape(
    const ShapeType& type,
    const std::vector<units::length::meter_t>& dimensions) {
  if (dimensions.size() != type.dimensions.size()) {
    throw std::invalid_argument(std::string(type.name) + " needs " +
                                std::to_string(type.dimensions.size()) +
                                " dimensions");
  }
  Values meters;
  for (std::size_t i = 0; i < dimensions.size(); ++i) {
    const auto value = dimensions[i].to<double>();
    if (!std::isfinite(value) || value <= 0) {
      throw std::invalid_argument(std::string(type.dimensions[i].name) +
                                  " must be above 0");
    }
    meters.push_back(value);
  }
  meters.pop_back();
  return std::make_unique<ExtrudedShape>(type.make_section(meters),
                                         dimensions.back());
}

std::unique_ptr<ExtrudedShape> CreateShape(
    std::string_view name,
    const std::vector<units::length::meter_t>& dimensions) {
  return CreateShape(FindShapeType(name), dimensions);
}
} // namespace hexametric::core::shapes
