/**
 * @file part_item.h
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief QML item that draws a part in 3D.
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
 * @license This project is released under the MIT license, see LICENSE.
 */
#ifndef HEXAMETRIC_GUI_PART_ITEM_H_
#define HEXAMETRIC_GUI_PART_ITEM_H_
#include <QColor>                  // for QColor
#include <QMatrix4x4>              // for QMatrix4x4
#include <QPointF>                 // for QPointF
#include <QQuaternion>             // for QQuaternion
#include <QQuickFramebufferObject> // for QQuickFramebufferObject

#include "hexametric/hexametric-gui/mesh.h" // for MeshPointer

namespace hexametric::gui {
/**
 * @brief Draws a part with OpenGL
 *
 * Drag with the left button to rotate, with another button to move, scroll to
 * zoom and double-click to reset.
 */
class PartItem : public QQuickFramebufferObject {
  Q_OBJECT
  Q_PROPERTY(hexametric::gui::MeshPointer mesh READ GetMesh WRITE SetMesh NOTIFY
                 meshChanged)
  Q_PROPERTY(QColor color READ GetColor WRITE SetColor NOTIFY colorChanged)

 public:
  explicit PartItem(QQuickItem* parent = nullptr);

  [[nodiscard]] Renderer* createRenderer() const override;

  [[nodiscard]] const MeshPointer& GetMesh() const { return mesh_; }
  void SetMesh(const MeshPointer& mesh);

  [[nodiscard]] const QColor& GetColor() const { return color_; }
  void SetColor(const QColor& color);

  [[nodiscard]] const QQuaternion& GetRotation() const { return rotation_; }

  /**
   * @brief From the part to the screen, for a part with a radius of 1
   */
  [[nodiscard]] QMatrix4x4 GetProjection() const;

  /**
   * @brief Show the whole part from one side
   *
   * @param degrees_down Turn the top of the part to the front
   * @param degrees_right Turn the left side of the part to the front
   */
  Q_INVOKABLE void showFrom(double degrees_down, double degrees_right);

  /**
   * @brief Show the whole part from the front, slightly from above
   */
  Q_INVOKABLE void resetView();

 signals:
  void meshChanged();
  void colorChanged();

 protected:
  void mousePressEvent(QMouseEvent* event) override;
  void mouseMoveEvent(QMouseEvent* event) override;
  void mouseDoubleClickEvent(QMouseEvent* event) override;
  void wheelEvent(QWheelEvent* event) override;

 private:
  // ! Convert to the range from -1 to 1 that OpenGL uses.
  [[nodiscard]] QPointF ToView(const QPointF& position) const;

  MeshPointer mesh_;
  QColor color_{"#9FB3C8"};
  QQuaternion rotation_;
  double zoom_{1};
  QPointF offset_;
  QPointF last_position_;
};
} // namespace hexametric::gui
#endif // HEXAMETRIC_GUI_PART_ITEM_H_
