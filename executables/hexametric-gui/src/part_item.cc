/**
 * @file part_item.cc
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief QML item that draws a part in 3D.
 *
 * @copyright Copyright (c) 2023 Supersonic Bee LLC
 * @license This project is released under the MIT license, see LICENSE.
 */
#include "hexametric/hexametric-gui/part_item.h" // for PartItem

#include <QMouseEvent>              // for QMouseEvent
#include <QOpenGLBuffer>            // for QOpenGLBuffer
#include <QOpenGLContext>           // for QOpenGLContext
#include <QOpenGLFramebufferObject> // for QOpenGLFramebufferObject
#include <QOpenGLFunctions>         // for QOpenGLFunctions
#include <QOpenGLShaderProgram>     // for QOpenGLShaderProgram
#include <QQuickWindow>             // for QQuickWindow
#include <QVector3D>                // for QVector3D
#include <QWheelEvent>              // for QWheelEvent
#include <QtMath>                   // for qDegreesToRadians
#include <algorithm>                // for std::clamp
#include <cmath>                    // for std::pow

namespace hexametric::gui {
namespace {
constexpr int kStride = 6 * sizeof(float);
constexpr float kViewAngle = 30;
// ! Far enough to see a part with a radius of 1 completely.
constexpr float kDistance = 4.1F;

// ! Radius of the ground grid for a part with a radius of 1.
constexpr float kGridRadius = 2.3F;

constexpr auto kVertexShader = R"(
attribute highp vec3 position;
attribute highp vec3 normal;
uniform highp mat4 projection;
uniform highp mat3 rotation;
varying highp vec3 surface;
void main() {
  surface = rotation * normal;
  gl_Position = projection * vec4(position, 1.0);
}
)";

// Light, a bright sky and a darker ground that metals reflect. Colors are
// mixed in linear space.
constexpr auto kFragmentShader = R"(
varying highp vec3 surface;
uniform highp vec3 color;
uniform highp float metalness;
uniform highp float roughness;

highp float sky(highp vec3 direction, highp float blur) {
  highp float horizon = smoothstep(-0.1 - blur, 0.2 + blur, direction.y);
  // A long lamp above the viewer
  highp float lamp = (1.0 - smoothstep(0.1, 0.3 + 0.5 * blur, abs(direction.y - 0.6)))
      * smoothstep(-0.4, 0.4, direction.z);
  return mix(0.26, 0.66, horizon) + (1.1 - 0.7 * blur) * lamp;
}

void main() {
  highp vec3 normal = normalize(surface);
  highp vec3 base = pow(color, vec3(2.2));
  highp vec3 light = normalize(vec3(-0.4, 0.7, 0.65));
  highp float direct = max(dot(normal, light), 0.0);
  // Light from the viewer keeps all visible faces bright enough
  highp float viewer = max(normal.z, 0.0);
  highp float ambient = mix(0.16, 0.42, 0.5 + 0.5 * normal.y);
  highp vec3 diffuse = base * (ambient + 0.18 * viewer + 0.62 * direct);

  highp vec3 mirrored = vec3(2.0 * normal.z * normal.xy,
                             2.0 * normal.z * normal.z - 1.0);
  highp float grazing = pow(1.0 - viewer, 5.0) * (1.0 - roughness);
  highp vec3 fresnel = mix(vec3(0.04), base, metalness);
  fresnel += (vec3(1.0) - fresnel) * grazing * 0.6;
  highp float shininess = 2.0 / max(pow(roughness, 4.0), 0.002) - 2.0;
  highp float halfway =
      max(dot(normal, normalize(light + vec3(0.0, 0.0, 1.0))), 0.0);
  highp float shine =
      min((shininess + 8.0) / 25.0, 6.0) * pow(halfway, shininess) * direct;
  highp vec3 mirror = fresnel * (sky(mirrored, roughness) + 0.35 * shine);
  // Rough metals scatter some light too
  highp vec3 result = diffuse * (1.0 - 0.7 * metalness) + mirror;
  gl_FragColor = vec4(pow(min(result, 1.0), vec3(1.0 / 2.2)), 1.0);
}
)";

// Lines and shadows in one color, which fade out away from the center
constexpr auto kFlatVertexShader = R"(
attribute highp vec3 position;
uniform highp mat4 projection;
varying highp vec3 place;
void main() {
  place = position;
  gl_Position = projection * vec4(position, 1.0);
}
)";

constexpr auto kFlatFragmentShader = R"(
varying highp vec3 place;
uniform highp vec4 color;
uniform highp float fade;
void main() {
  highp float alpha = color.a;
  if (fade > 0.0) {
    alpha *= 1.0 - smoothstep(0.3, 1.0, length(place.xz) / fade);
  }
  gl_FragColor = vec4(color.rgb * alpha, alpha);
}
)";

class PartRenderer : public QQuickFramebufferObject::Renderer {
 public:
  QOpenGLFramebufferObject* createFramebufferObject(
      const QSize& size) override {
    QOpenGLFramebufferObjectFormat format;
    format.setAttachment(QOpenGLFramebufferObject::CombinedDepthStencil);
    format.setSamples(4);
    return new QOpenGLFramebufferObject(size, format);
  }

  void synchronize(QQuickFramebufferObject* item) override {
    const auto* part = static_cast<PartItem*>(item);
    window_ = part->window();
    projection_ = part->GetProjection();
    rotation_ = part->GetRotation().toRotationMatrix();
    style_ = part->GetStyle();
    if (mesh_ != part->GetMesh()) {
      mesh_ = part->GetMesh();
      changed_ = true;
    }
  }

  void render() override {
    auto* gl = QOpenGLContext::currentContext()->functions();
    gl->glClearColor(0, 0, 0, 0);
    gl->glDepthMask(GL_TRUE);
    gl->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (mesh_ && Prepare()) {
      gl->glDisable(GL_CULL_FACE);
      gl->glDisable(GL_DEPTH_TEST);
      gl->glEnable(GL_BLEND);
      gl->glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
      gl->glLineWidth(std::max(
          1.0F, static_cast<float>(window_->effectiveDevicePixelRatio())));
      if (style_.grid) {
        DrawGround(gl);
      }
      gl->glEnable(GL_DEPTH_TEST);
      gl->glDepthFunc(GL_LEQUAL);
      if (style_.mode == PartItem::Wireframe) {
        DrawFlat(gl, wireframe_, GL_LINES, mesh_->wireframe.size(), projection_,
                 style_.wire_color);
      } else {
        // Move faces back a bit, so that the edges on them stay visible
        gl->glEnable(GL_POLYGON_OFFSET_FILL);
        gl->glPolygonOffset(1, 1);
        DrawFaces(gl);
        gl->glDisable(GL_POLYGON_OFFSET_FILL);
        if (style_.mode == PartItem::ShadedWithEdges) {
          auto color = style_.color.darker(300);
          color.setAlphaF(0.75);
          DrawFlat(gl, edges_, GL_LINES, mesh_->edges.size(), projection_,
                   color);
        }
      }
      gl->glDisable(GL_DEPTH_TEST);
      gl->glDisable(GL_BLEND);
    }
    window_->resetOpenGLState();
  }

 private:
  /**
   * @brief Compile the shaders once, and upload the mesh if it is new
   */
  bool Prepare() {
    if (!faces_program_.isLinked()) {
      if (failed_) {
        return false;
      }
      failed_ = !Link(faces_program_, kVertexShader, kFragmentShader) ||
                !Link(flat_program_, kFlatVertexShader, kFlatFragmentShader) ||
                !triangles_.create() || !edges_.create() ||
                !wireframe_.create() || !grid_.create();
      if (failed_) {
        qWarning("Can't draw the part: %s %s", qPrintable(faces_program_.log()),
                 qPrintable(flat_program_.log()));
        return false;
      }
    }
    if (changed_) {
      Upload(triangles_, mesh_->triangles);
      Upload(edges_, mesh_->edges);
      Upload(wireframe_, mesh_->wireframe);
      changed_ = false;
    }
    return true;
  }

  static bool Link(QOpenGLShaderProgram& program, const char* vertex,
                   const char* fragment) {
    program.addShaderFromSourceCode(QOpenGLShader::Vertex, vertex);
    program.addShaderFromSourceCode(QOpenGLShader::Fragment, fragment);
    program.bindAttributeLocation("position", 0);
    program.bindAttributeLocation("normal", 1);
    return program.link();
  }

  static void Upload(QOpenGLBuffer& buffer, const std::vector<float>& values) {
    buffer.bind();
    buffer.allocate(values.data(),
                    static_cast<int>(values.size() * sizeof(float)));
    buffer.release();
  }

  void DrawFaces(QOpenGLFunctions* gl) {
    faces_program_.bind();
    faces_program_.setUniformValue("projection", projection_);
    faces_program_.setUniformValue("rotation", rotation_);
    faces_program_.setUniformValue(
        "color", QVector3D(static_cast<float>(style_.color.redF()),
                           static_cast<float>(style_.color.greenF()),
                           static_cast<float>(style_.color.blueF())));
    faces_program_.setUniformValue("metalness",
                                   static_cast<float>(style_.metalness));
    faces_program_.setUniformValue("roughness",
                                   static_cast<float>(style_.roughness));
    triangles_.bind();
    faces_program_.enableAttributeArray(0);
    faces_program_.enableAttributeArray(1);
    faces_program_.setAttributeBuffer(0, GL_FLOAT, 0, 3, kStride);
    faces_program_.setAttributeBuffer(1, GL_FLOAT, kStride / 2, 3, kStride);
    gl->glDrawArrays(GL_TRIANGLES, 0,
                     static_cast<int>(mesh_->triangles.size() / 6));
    faces_program_.disableAttributeArray(0);
    faces_program_.disableAttributeArray(1);
    triangles_.release();
    faces_program_.release();
  }

  /**
   * @param fade Distance from the center where the color ends, 0 for no fading
   */
  void DrawFlat(QOpenGLFunctions* gl, QOpenGLBuffer& buffer, GLenum mode,
                std::size_t values, const QMatrix4x4& projection,
                const QColor& color, float fade = 0) {
    flat_program_.bind();
    flat_program_.setUniformValue("projection", projection);
    flat_program_.setUniformValue("color", color);
    flat_program_.setUniformValue("fade", fade);
    buffer.bind();
    flat_program_.enableAttributeArray(0);
    flat_program_.setAttributeBuffer(0, GL_FLOAT, 0, 3, kStride);
    gl->glDrawArrays(mode, 0, static_cast<int>(values / 6));
    flat_program_.disableAttributeArray(0);
    buffer.release();
    flat_program_.release();
  }

  /**
   * @brief Grid and shadow on the plane below the part
   */
  void DrawGround(QOpenGLFunctions* gl) {
    const auto ground = static_cast<float>(-mesh_->size[1] / mesh_->radius / 2);
    const auto step = static_cast<float>(style_.grid_step);
    if (grid_ground_ != ground || grid_step_ != step) {
      grid_ground_ = ground;
      grid_step_ = step;
      std::vector<float> lines;
      const int count = static_cast<int>(kGridRadius / step);
      for (int i = -count; i <= count; ++i) {
        const auto at = static_cast<float>(i) * step;
        const auto end = std::sqrt(kGridRadius * kGridRadius - at * at);
        lines.insert(lines.end(), {at,   ground, -end, 0, 0, 0, //
                                   at,   ground, end,  0, 0, 0, //
                                   -end, ground, at,   0, 0, 0, //
                                   end,  ground, at,   0, 0, 0});
      }
      grid_size_ = lines.size();
      Upload(grid_, lines);
    }
    DrawFlat(gl, grid_, GL_LINES, grid_size_, projection_, style_.grid_color,
             kGridRadius);

    // From below, the ground would hide the part
    const bool from_below = rotation_(2, 1) < -0.01F;
    if (from_below || style_.mode == PartItem::Wireframe) {
      return;
    }
    // Many lamps next to each other make the border of the shadow soft
    const int lamps = mesh_->triangles.size() < 5'000'000 ? 24 : 6;
    constexpr int kDarkness = 110;
    gl->glEnable(GL_STENCIL_TEST);
    gl->glStencilOp(GL_KEEP, GL_KEEP, GL_INCR);
    for (int lamp = 0; lamp < lamps; ++lamp) {
      // Evenly distributed on a disk
      constexpr float kGoldenAngle = 2.39996F;
      const auto angle = static_cast<float>(lamp) * kGoldenAngle;
      const auto distance =
          0.16F * std::sqrt((static_cast<float>(lamp) + 0.5F) /
                            static_cast<float>(lamps));
      const auto x = 0.1F + distance * std::cos(angle);
      const auto z = -0.06F + distance * std::sin(angle);
      // Move each point down to the ground, away from the lamp
      const QMatrix4x4 flatten(1, x, 0, -x * ground, //
                               0, 0, 0, ground,      //
                               0, z, 1, -z * ground, //
                               0, 0, 0, 1);
      // Draw each place only once, no matter how many faces are above it
      gl->glClear(GL_STENCIL_BUFFER_BIT);
      gl->glStencilFunc(GL_EQUAL, 0, 0xFF);
      DrawFlat(gl, triangles_, GL_TRIANGLES, mesh_->triangles.size(),
               projection_ * flatten, QColor(0, 0, 0, kDarkness / lamps));
    }
    gl->glDisable(GL_STENCIL_TEST);
  }

  QQuickWindow* window_{nullptr};
  MeshPointer mesh_;
  bool changed_{false};
  bool failed_{false};
  QMatrix4x4 projection_;
  QMatrix3x3 rotation_;
  PartItem::Style style_{};
  float grid_ground_{0};
  float grid_step_{0};
  std::size_t grid_size_{0};
  QOpenGLShaderProgram faces_program_;
  QOpenGLShaderProgram flat_program_;
  QOpenGLBuffer triangles_{QOpenGLBuffer::VertexBuffer};
  QOpenGLBuffer edges_{QOpenGLBuffer::VertexBuffer};
  QOpenGLBuffer wireframe_{QOpenGLBuffer::VertexBuffer};
  QOpenGLBuffer grid_{QOpenGLBuffer::VertexBuffer};
};
} // namespace

PartItem::PartItem(QQuickItem* parent) : QQuickFramebufferObject(parent) {
  setAcceptedMouseButtons(Qt::LeftButton | Qt::RightButton | Qt::MiddleButton);
  // Qt Quick's y axis points down, the one of OpenGL points up
  setMirrorVertically(true);
  connect(this, &PartItem::styleChanged, this, &QQuickItem::update);
  connect(this, &PartItem::styleChanged, this, &PartItem::gridStepChanged);
  connect(this, &PartItem::meshChanged, this, &PartItem::gridStepChanged);
  animation_.setStartValue(0.0);
  animation_.setEndValue(1.0);
  animation_.setEasingCurve(QEasingCurve::InOutCubic);
  connect(&animation_, &QVariantAnimation::valueChanged, this,
          [this](const QVariant& value) {
            const auto done = value.toDouble();
            camera_ = {QQuaternion::slerp(start_.rotation, target_.rotation,
                                          static_cast<float>(done)),
                       start_.zoom + (target_.zoom - start_.zoom) * done,
                       start_.offset + (target_.offset - start_.offset) * done};
            emit viewChanged();
            update();
          });
  showView("isometric", false);
}

QQuickFramebufferObject::Renderer* PartItem::createRenderer() const {
  return new PartRenderer;
}

void PartItem::SetMesh(const MeshPointer& mesh) {
  if (mesh != mesh_) {
    mesh_ = mesh;
    emit meshChanged();
    // The axes depend on the mesh
    emit viewChanged();
    if (keep_fitting_) {
      Fit(animation_.state() == QAbstractAnimation::Running ? target_.rotation
                                                            : camera_.rotation,
          false);
    }
    update();
  }
}

PartItem::Style PartItem::GetStyle() const {
  return {color_,      metalness_,
          roughness_,  render_mode_,
          wire_color_, grid_,
          grid_color_, mesh_ ? GetGridStep() / mesh_->radius : 1};
}

double PartItem::GetGridStep() const {
  if (!mesh_ || !(grid_unit_ > 0)) {
    return 0;
  }
  // The next 1, 2 or 5 with zeros that gives about ten cells below the part
  const auto wanted = mesh_->radius / 5 / grid_unit_;
  const auto power = std::pow(10, std::floor(std::log10(wanted)));
  for (const int step : {1, 2, 5}) {
    if (step * power >= wanted) {
      return step * power * grid_unit_;
    }
  }
  return 10 * power * grid_unit_;
}

void PartItem::SetPerspective(bool perspective) {
  if (perspective != perspective_) {
    perspective_ = perspective;
    if (keep_fitting_) {
      Fit(camera_.rotation, false);
    }
    emit viewChanged();
    update();
  }
}

QMatrix4x4 PartItem::GetProjection() const { return GetProjection(camera_); }

QMatrix4x4 PartItem::GetProjection(const Camera& camera) const {
  const auto width = static_cast<float>(std::max(1.0, this->width()));
  const auto height = static_cast<float>(std::max(1.0, this->height()));
  const auto zoom = static_cast<float>(camera.zoom);
  // The grid is larger than the part
  constexpr float kNear = kDistance - kGridRadius - 0.3F;
  constexpr float kFar = kDistance + kGridRadius + 0.3F;
  QMatrix4x4 matrix;
  // Zoom the picture instead of moving closer, so the part is never cut
  matrix.translate(static_cast<float>(camera.offset.x()),
                   static_cast<float>(camera.offset.y()));
  matrix.scale(zoom, zoom, 1);
  if (perspective_) {
    matrix.perspective(kViewAngle, width / height, kNear, kFar);
  } else {
    // The same size as in the perspective at the center of the part
    const auto top = kDistance * std::tan(qDegreesToRadians(kViewAngle / 2));
    const auto right = top * width / height;
    matrix.ortho(-right, right, -top, top, kNear, kFar);
  }
  matrix.translate(0, 0, -kDistance);
  matrix.rotate(camera.rotation);
  return matrix;
}

QVariantList PartItem::GetAxes() const {
  const auto axes = (mesh_ ? *mesh_ : Mesh{}).axes;
  QVariantList directions;
  for (const auto& axis : axes) {
    directions.push_back(
        camera_.rotation.rotatedVector(QVector3D(axis[0], axis[1], axis[2])));
  }
  return directions;
}

void PartItem::showView(const QString& name, bool animated) {
  // Turn the top (around x) and the left side (around y) to the front
  float down = 0;
  float right = 0;
  if (name == "isometric") {
    down = 25;
    right = -35;
  } else if (name == "back") {
    right = 180;
  } else if (name == "top") {
    down = 90;
  } else if (name == "bottom") {
    down = -90;
  } else if (name == "left") {
    right = 90;
  } else if (name == "right") {
    right = -90;
  }
  view_ = name;
  Fit(QQuaternion::fromAxisAndAngle(1, 0, 0, down) *
          QQuaternion::fromAxisAndAngle(0, 1, 0, right),
      animated);
  emit viewChanged();
}

void PartItem::fit() {
  Fit(animation_.state() == QAbstractAnimation::Running ? target_.rotation
                                                        : camera_.rotation,
      true);
}

void PartItem::Fit(const QQuaternion& rotation, bool animated) {
  animation_.stop();
  keep_fitting_ = true;
  target_ = FitCamera(rotation);
  fit_zoom_ = target_.zoom;
  if (animated && mesh_ && duration_ > 0) {
    start_ = camera_;
    animation_.setDuration(duration_);
    animation_.start();
  } else {
    camera_ = target_;
    update();
  }
}

PartItem::Camera PartItem::FitCamera(const QQuaternion& rotation) const {
  // Leave space for the controls around the part
  constexpr double kFilled = 0.7;
  Camera camera{rotation, 1, {}};
  if (mesh_) {
    // Look where the corners of the bounding box are on the screen
    const auto projection = GetProjection(camera);
    QPointF low(INFINITY, INFINITY);
    QPointF high(-INFINITY, -INFINITY);
    for (int corner = 0; corner < 8; ++corner) {
      QVector3D point;
      for (int axis = 0; axis < 3; ++axis) {
        const auto half =
            static_cast<float>(mesh_->size[axis] / mesh_->radius / 2);
        point[axis] = (corner >> axis & 1) != 0 ? half : -half;
      }
      const auto position = projection.map(point);
      low = {std::min(low.x(), qreal{position.x()}),
             std::min(low.y(), qreal{position.y()})};
      high = {std::max(high.x(), qreal{position.x()}),
              std::max(high.y(), qreal{position.y()})};
    }
    const auto size = high - low;
    camera.zoom = 2 * kFilled / std::max({size.x(), size.y(), 1e-6});
    camera.offset = -camera.zoom * (low + high) / 2;
  }
  return camera;
}

void PartItem::geometryChanged(const QRectF& geometry, const QRectF& old) {
  QQuickFramebufferObject::geometryChanged(geometry, old);
  if (keep_fitting_ && geometry.size() != old.size()) {
    Fit(animation_.state() == QAbstractAnimation::Running ? target_.rotation
                                                          : camera_.rotation,
        false);
  }
}

void PartItem::mousePressEvent(QMouseEvent* event) {
  last_position_ = event->localPos();
}

void PartItem::mouseMoveEvent(QMouseEvent* event) {
  animation_.stop();
  if ((event->buttons() & Qt::LeftButton) != 0) {
    const auto move = event->localPos() - last_position_;
    constexpr float kDegreesPerPixel = 0.5F;
    camera_.rotation =
        (QQuaternion::fromAxisAndAngle(
             1, 0, 0, static_cast<float>(move.y()) * kDegreesPerPixel) *
         QQuaternion::fromAxisAndAngle(
             0, 1, 0, static_cast<float>(move.x()) * kDegreesPerPixel) *
         camera_.rotation)
            .normalized();
    view_.clear();
    emit viewChanged();
  } else {
    keep_fitting_ = false;
    camera_.offset += ToView(event->localPos()) - ToView(last_position_);
  }
  last_position_ = event->localPos();
  emit navigated();
  update();
}

void PartItem::mouseDoubleClickEvent(QMouseEvent* /*event*/) { fit(); }

void PartItem::wheelEvent(QWheelEvent* event) {
  animation_.stop();
  const auto zoom =
      std::clamp(camera_.zoom * std::pow(1.0015, event->angleDelta().y()),
                 fit_zoom_ * 0.3, fit_zoom_ * 60);
  // Keep the point below the mouse where it is
  const auto mouse = ToView(event->position());
  camera_.offset = mouse + (camera_.offset - mouse) * (zoom / camera_.zoom);
  camera_.zoom = zoom;
  keep_fitting_ = false;
  emit navigated();
  update();
}

QPointF PartItem::ToView(const QPointF& position) const {
  return {position.x() / width() * 2 - 1, 1 - position.y() / height() * 2};
}
} // namespace hexametric::gui
