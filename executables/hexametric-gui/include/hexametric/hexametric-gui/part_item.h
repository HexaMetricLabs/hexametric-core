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
#include <QString>                 // for QString
#include <QVariantList>            // for QVariantList

#include "hexametric/hexametric-gui/mesh.h" // for MeshPointer

namespace hexametric::gui {
/**
 * @brief Draws a part with OpenGL
 *
 * Drag with the left button to rotate, with another button to move, scroll to
 * zoom and double-click to fit the part into the view.
 */
class PartItem : public QQuickFramebufferObject {
  Q_OBJECT
  Q_PROPERTY(hexametric::gui::MeshPointer mesh READ GetMesh WRITE SetMesh NOTIFY
                 meshChanged)
  Q_PROPERTY(QString view READ GetView NOTIFY viewChanged)
  Q_PROPERTY(bool perspective READ IsPerspective NOTIFY viewChanged)
  Q_PROPERTY(QVariantList axes READ GetAxes NOTIFY viewChanged)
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
   * @brief "perspective", "front", "top" or "side", or empty after the part was
   * rotated
   */
  [[nodiscard]] const QString& GetView() const { return view_; }

  /**
   * @brief True for a perspective, false for an orthographic projection
   */
  [[nodiscard]] bool IsPerspective() const { return perspective_; }

  /**
   * @brief Directions of the x, y and z axis of the part on the screen, as
   * QVector3D with y upwards and z to the viewer
   */
  [[nodiscard]] QVariantList GetAxes() const;

  /**
   * @brief Show the whole part from one side, see GetView()
   */
  Q_INVOKABLE void showView(const QString& name);

  /**
   * @brief Show the whole part without rotating it
   */
  Q_INVOKABLE void fit();

 signals:
  void meshChanged();
  void colorChanged();
  void viewChanged();
  // ! The user rotated, moved or zoomed the part.
  void navigated();

 protected:
  void geometryChanged(const QRectF& geometry, const QRectF& old) override;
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
  QString view_;
  bool perspective_{true};
  // ! Fit again if the part or the size of the item changes, until the user
  // ! moves or zooms.
  bool keep_fitting_{true};
  double fit_zoom_{1};
  double zoom_{1};
  QPointF offset_;
  QPointF last_position_;
};
} // namespace hexametric::gui
#endif // HEXAMETRIC_GUI_PART_ITEM_H_
