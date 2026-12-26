/**
 * @file shape_types.h
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief The shapes that are defined by their dimensions.
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
 * @license This project is released under the MIT license, see LICENSE.
 */
#ifndef HEXAMETRIC_CORE_SHAPES_SHAPE_TYPES_H_
#define HEXAMETRIC_CORE_SHAPES_SHAPE_TYPES_H_
#include <memory>      // for std::unique_ptr
#include <string_view> // for std::string_view
#include <vector>      // for std::vector

#include "hexametric/hexametric-core/shapes/extruded_shape.h" // for ExtrudedShape
#include "hexametric/third_party/units/units.h"               // for units::*

namespace hexametric::core::shapes {
struct Dimension {
  std::string_view name;
  // ! A common size. The defaults of a shape type make a valid shape.
  units::length::meter_t default_value;
};

/**
 * @brief A shape that can be created from its dimensions
 */
struct ShapeType {
  std::string_view name;
  // ! The last dimension is always the length.
  std::vector<Dimension> dimensions;
  // ! Calculates the cross-section from all dimensions but the length.
  Section (*make_section)(const std::vector<double>& meters);
};

/**
 * @brief All shape types. Edges are sharp, rolling radii are not included.
 */
const std::vector<ShapeType>& ShapeTypes();

/**
 * @brief Find a shape type. Case, spaces and punctuation don't matter.
 *
 * @throws std::invalid_argument if the shape is unknown
 */
const ShapeType& FindShapeType(std::string_view name);

/**
 * @brief Create a shape
 *
 * @param type The shape type
 * @param dimensions One value for each entry of ShapeType::dimensions
 * @throws std::invalid_argument if the dimensions don't make a valid shape
 */
std::unique_ptr<ExtrudedShape> CreateShape(
    const ShapeType& type,
    const std::vector<units::length::meter_t>& dimensions);

/**
 * @brief Create a shape by the name of its type
 */
std::unique_ptr<ExtrudedShape> CreateShape(
    std::string_view name,
    const std::vector<units::length::meter_t>& dimensions);
} // namespace hexametric::core::shapes
#endif // HEXAMETRIC_CORE_SHAPES_SHAPE_TYPES_H_
