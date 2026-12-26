/**
 * @file dxf_section.h
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Cross-sections from DXF drawings.
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
 * @license This project is released under the MIT license, see LICENSE.
 */
#ifndef HEXAMETRIC_CORE_SHAPES_DXF_SECTION_H_
#define HEXAMETRIC_CORE_SHAPES_DXF_SECTION_H_
#include <filesystem> // for std::filesystem::path
#include <istream>    // for std::istream
#include <optional>   // for std::optional

#include "hexametric/hexametric-core/shapes/extruded_shape.h" // for Section
#include "hexametric/third_party/units/units.h"               // for units::*

namespace hexametric::core::shapes {
/**
 * @brief Read the cross-section of a part from a text DXF drawing
 *
 * The outline can be made of lines, arcs, circles, ellipses and polylines. A
 * closed loop inside of another one is a hole. Texts, dimensions and hatches
 * are ignored. Extrude the section with ExtrudedShape.
 *
 * @param unit Used if the drawing doesn't store its unit
 * @throws std::invalid_argument if the file isn't valid, has other entities or
 * the outline isn't closed
 */
Section ReadDxfSection(const std::filesystem::path& file,
                       units::length::meter_t unit = units::length::meter_t{
                           1e-3});

/**
 * @brief Read a cross-section from a stream
 */
Section ReadDxfSection(std::istream& stream,
                       units::length::meter_t unit = units::length::meter_t{
                           1e-3});

/**
 * @brief The unit that a drawing stores, or nothing if it doesn't have one
 *
 * @throws std::invalid_argument if the file isn't valid
 */
std::optional<units::length::meter_t> ReadDxfUnit(
    const std::filesystem::path& file);
} // namespace hexametric::core::shapes
#endif // HEXAMETRIC_CORE_SHAPES_DXF_SECTION_H_
