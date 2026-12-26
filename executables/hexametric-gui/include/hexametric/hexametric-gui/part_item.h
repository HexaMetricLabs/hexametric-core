/**
 * @file part_item.h
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief QML item that draws a part in 3D.
 *
 * @copyright Copyright (c) 2023 Supersonic Bee LLC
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
#include <QVariantAnimation>       // for QVariantAnimation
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
  Q_PROPERTY(bool perspective READ IsPerspective WRITE SetPerspective NOTIFY
                 viewChanged)
  Q_PROPERTY(QVariantList axes READ GetAxes NOTIFY viewChanged)
  Q_PROPERTY(double gridStep READ GetGridStep NOTIFY gridStepChanged)
  // Only for drawing
  Q_PROPERTY(QColor color MEMBER color_ NOTIFY styleChanged)
  Q_PROPERTY(double metalness MEMBER metalness_ NOTIFY styleChanged)
  Q_PROPERTY(double roughness MEMBER roughness_ NOTIFY styleChanged)
  Q_PROPERTY(RenderMode renderMode MEMBER render_mode_ NOTIFY styleChanged)
  Q_PROPERTY(QColor wireColor MEMBER wire_color_ NOTIFY styleChanged)
  Q_PROPERTY(bool grid MEMBER grid_ NOTIFY styleChanged)
  Q_PROPERTY(QColor gridColor MEMBER grid_color_ NOTIFY styleChanged)
  Q_PROPERTY(double gridUnit MEMBER grid_unit_ NOTIFY styleChanged)
  // Duration of camera movements in ms
  Q_PROPERTY(int duration MEMBER duration_ NOTIFY styleChanged)

 public:
  enum RenderMode { Shaded, ShadedWithEdges, Wireframe };
  Q_ENUM(RenderMode)

  /**
   * @brief How the renderer draws the part
   */
  struct Style {
    QColor color;
    double metalness;
    double roughness;
    RenderMode mode;
    QColor wire_color;
    bool grid;
    QColor grid_color;
    // ! Distance of the grid lines, for a part with a radius of 1.
    double grid_step;
  };

  explicit PartItem(QQuickItem* parent = nullptr);

  [[nodiscard]] Renderer* createRenderer() const override;

  [[nodiscard]] const MeshPointer& GetMesh() const { return mesh_; }
  void SetMesh(const MeshPointer& mesh);

  [[nodiscard]] Style GetStyle() const;

  [[nodiscard]] const QQuaternion& GetRotation() const {
    return camera_.rotation;
  }

  /**
   * @brief From the part to the screen, for a part with a radius of 1
   */
  [[nodiscard]] QMatrix4x4 GetProjection() const;

  /**
   * @brief "isometric", "front", "back", "top", "bottom", "left" or "right", or
   * empty after the part was rotated
   */
  [[nodiscard]] const QString& GetView() const { return view_; }

  /**
   * @brief True for a perspective, false for an orthographic projection
   */
  [[nodiscard]] bool IsPerspective() const { return perspective_; }
  void SetPerspective(bool perspective);

  /**
   * @brief Directions of the x, y and z axis of the part on the screen, as
   * QVector3D with y upwards and z to the viewer
   */
  [[nodiscard]] QVariantList GetAxes() const;

  /**
   * @brief Distance of the grid lines in meters, a round number of grid units
   */
  [[nodiscard]] double GetGridStep() const;

  /**
   * @brief Show the whole part from one side, see GetView()
   */
  Q_INVOKABLE void showView(const QString& name, bool animated = true);

  /**
   * @brief Show the whole part without rotating it
   */
  Q_INVOKABLE void fit();

 signals:
  void meshChanged();
  void styleChanged();
  void gridStepChanged();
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
  struct Camera {
    QQuaternion rotation;
    double zoom{1};
    QPointF offset;
  };

  [[nodiscard]] QMatrix4x4 GetProjection(const Camera& camera) const;

  /**
   * @brief The camera that shows the whole part with a rotation
   */
  [[nodiscard]] Camera FitCamera(const QQuaternion& rotation) const;

  /**
   * @brief Show the whole part, and keep doing so if its size changes
   */
  void Fit(const QQuaternion& rotation, bool animated);

  // ! Convert to the range from -1 to 1 that OpenGL uses.
  [[nodiscard]] QPointF ToView(const QPointF& position) const;

  MeshPointer mesh_;
  QColor color_{"#9FB3C8"};
  double metalness_{0};
  double roughness_{0.5};
  RenderMode render_mode_{ShadedWithEdges};
  QColor wire_color_{"#FFFFFF"};
  bool grid_{true};
  QColor grid_color_{"#808080"};
  double grid_unit_{1e-3};
  int duration_{0};

  Camera camera_;
  Camera start_;
  Camera target_;
  QVariantAnimation animation_;
  QString view_;
  bool perspective_{true};
  // ! Fit again if the part or the size of the item changes, until the user
  // ! moves or zooms.
  bool keep_fitting_{true};
  double fit_zoom_{1};
  QPointF last_position_;
};
} // namespace hexametric::gui
#endif // HEXAMETRIC_GUI_PART_ITEM_H_
