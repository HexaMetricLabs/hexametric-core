/**
 * @file extruded_shape.h
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Shapes with a constant cross-section.
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
 * @license This project is released under the MIT license, see LICENSE.
 */
#ifndef HEXAMETRIC_CORE_SHAPES_EXTRUDED_SHAPE_H_
#define HEXAMETRIC_CORE_SHAPES_EXTRUDED_SHAPE_H_
#include <vector> // for std::vector

#include "hexametric/hexametric-core/shapes/shape.h" // for Shape
#include "hexametric/third_party/units/units.h"      // for units::*

namespace hexametric::core::shapes {
/**
 * @brief A point of a cross-section, in meters
 */
struct Point {
  double x;
  double y;
};

/**
 * @brief The cross-section of an extruded shape
 */
struct Section {
  units::area::square_meter_t area;
  // ! Length of all edges, including the edges of holes.
  units::length::meter_t perimeter;
  // ! Closed loops for drawing. Holes are loops inside of another loop, and
  // ! curves are approximated with short lines.
  std::vector<std::vector<Point>> outline;
};

/**
 * @brief A cross-section times a length
 */
class ExtrudedShape : public Shape {
 public:
  /**
   * @throws std::invalid_argument if the length or the area isn't above 0
   */
  ExtrudedShape(Section section, units::length::meter_t length);

  [[nodiscard]] units::volume::cubic_meter_t GetVolume() const override;
  [[nodiscard]] units::area::square_meter_t GetSurfaceArea() const override;
  [[nodiscard]] std::optional<units::area::square_meter_t> GetSectionArea()
      const override;

  [[nodiscard]] const Section& GetSection() const { return section_; }
  [[nodiscard]] units::length::meter_t GetLength() const { return length_; }

 private:
  Section section_;
  units::length::meter_t length_;
};
} // namespace hexametric::core::shapes
#endif // HEXAMETRIC_CORE_SHAPES_EXTRUDED_SHAPE_H_
