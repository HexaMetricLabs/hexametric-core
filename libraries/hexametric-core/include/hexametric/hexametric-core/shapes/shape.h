/**
 * @file shape.h
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Base class of all shapes.
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
 * @license This project is released under the MIT license, see LICENSE.
 */
#ifndef HEXAMETRIC_CORE_SHAPES_SHAPE_H_
#define HEXAMETRIC_CORE_SHAPES_SHAPE_H_
#include <optional> // for std::optional

#include "hexametric/third_party/units/units.h" // for units::*

namespace hexametric::core::shapes {
/**
 * @brief A solid with a volume and a surface area
 */
class Shape {
 public:
  virtual ~Shape() = default;

  [[nodiscard]] virtual units::volume::cubic_meter_t GetVolume() const = 0;

  /**
   * @brief The whole surface, including the inside of hollow shapes
   */
  [[nodiscard]] virtual units::area::square_meter_t GetSurfaceArea() const = 0;

  /**
   * @brief Area of the cross-section, if it is the same along the whole length
   */
  [[nodiscard]] virtual std::optional<units::area::square_meter_t>
  GetSectionArea() const {
    return std::nullopt;
  }

 protected:
  Shape() = default;
  Shape(const Shape&) = default;
  Shape(Shape&&) = default;
  Shape& operator=(const Shape&) = default;
  Shape& operator=(Shape&&) = default;
};
} // namespace hexametric::core::shapes
#endif // HEXAMETRIC_CORE_SHAPES_SHAPE_H_
