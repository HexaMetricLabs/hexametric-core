/**
 * @file stl_shape.h
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Shapes from STL files.
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
 * @license This project is released under the MIT license, see LICENSE.
 */
#ifndef HEXAMETRIC_CORE_SHAPES_STL_SHAPE_H_
#define HEXAMETRIC_CORE_SHAPES_STL_SHAPE_H_
#include <array>      // for std::array
#include <filesystem> // for std::filesystem::path
#include <istream>    // for std::istream
#include <vector>     // for std::vector

#include "hexametric/hexametric-core/shapes/shape.h" // for Shape
#include "hexametric/third_party/units/units.h"      // for units::*

namespace hexametric::core::shapes {
/**
 * @brief A closed 3D model from a text or binary STL file
 *
 * Bodies that overlap are counted twice, so join them before the export.
 */
class StlShape : public Shape {
 public:
  /**
   * @brief Read an STL file
   *
   * @param unit STL files don't store their unit, millimeters are common
   * @throws std::invalid_argument if the file isn't valid or the model isn't
   * closed
   */
  explicit StlShape(const std::filesystem::path& file,
                    units::length::meter_t unit = units::length::meter_t{1e-3});

  /**
   * @brief Read STL data from a stream, which must be opened as binary
   */
  explicit StlShape(std::istream& stream,
                    units::length::meter_t unit = units::length::meter_t{1e-3});

  [[nodiscard]] units::volume::cubic_meter_t GetVolume() const override {
    return volume_;
  }
  [[nodiscard]] units::area::square_meter_t GetSurfaceArea() const override {
    return surface_area_;
  }

  /**
   * @brief Size of the model along x, y and z
   */
  [[nodiscard]] const std::array<units::length::meter_t, 3>& GetSize() const {
    return size_;
  }

  /**
   * @brief Three corners for each triangle in meters, counterclockwise if seen
   * from outside
   */
  [[nodiscard]] const std::vector<std::array<double, 3>>& GetCorners() const {
    return corners_;
  }

 private:
  void Read(std::istream& stream, double unit);

  units::volume::cubic_meter_t volume_{0};
  units::area::square_meter_t surface_area_{0};
  std::array<units::length::meter_t, 3> size_{};
  std::vector<std::array<double, 3>> corners_;
};
} // namespace hexametric::core::shapes
#endif // HEXAMETRIC_CORE_SHAPES_STL_SHAPE_H_
