/**
 * @file mesh.h
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Triangles and edges to draw a shape in 3D.
 *
 * @copyright Copyright (c) 2023 Supersonic Bee LLC
 * @license This project is released under the MIT license, see LICENSE.
 */
#ifndef HEXAMETRIC_GUI_MESH_H_
#define HEXAMETRIC_GUI_MESH_H_
#include <QMetaType>                                   // for Q_DECLARE_METATYPE
#include <array>                                       // for std::array
#include <hexametric/hexametric-core/shapes/shapes.hh> // for ExtrudedShape
#include <memory>                                      // for std::shared_ptr
#include <vector>                                      // for std::vector

namespace hexametric::gui {
/**
 * @brief A shape for drawing. It is centered and scaled to a radius of 1, the
 * y axis points up.
 */
struct Mesh {
  // ! Position and normal (6 values) for each corner of the triangles.
  std::vector<float> triangles;
  // ! Position and normal for both ends of each visible edge.
  std::vector<float> edges;
  // ! Like edges, plus lines that show the form of round faces.
  std::vector<float> wireframe;
  // ! Real size along x, y and z in meters.
  std::array<double, 3> size{};
  // ! Directions of the x, y and z axis of the part.
  std::array<std::array<float, 3>, 3> axes{{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}};
  // ! Real radius in meters.
  double radius = 0;
};
using MeshPointer = std::shared_ptr<const Mesh>;

/**
 * @brief The cross-section is parallel to the screen, its front is at +z
 */
MeshPointer MakeMesh(const core::shapes::ExtrudedShape& shape);

/**
 * @brief STL models have z upwards, this turns them to y upwards
 */
MeshPointer MakeMesh(const core::shapes::StlShape& shape);
} // namespace hexametric::gui
Q_DECLARE_METATYPE(hexametric::gui::MeshPointer)
#endif // HEXAMETRIC_GUI_MESH_H_
