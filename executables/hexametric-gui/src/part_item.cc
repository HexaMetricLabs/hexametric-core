/**
 * @file part_item.cc
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief QML item that draws a part in 3D.
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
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
#include <QWheelEvent>              // for QWheelEvent
#include <algorithm>                // for std::clamp
#include <cmath>                    // for std::pow

namespace hexametric::gui {
namespace {
constexpr int kStride = 6 * sizeof(float);
constexpr float kViewAngle = 30;
// ! Far enough to see a part with a radius of 1 completely.
constexpr float kDistance = 4.1F;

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

constexpr auto kFragmentShader = R"(
varying highp vec3 surface;
uniform highp vec3 color;
uniform highp float shaded;
void main() {
  if (shaded < 0.5) {
    gl_FragColor = vec4(color, 1.0);
    return;
  }
  highp vec3 normal = normalize(surface);
  highp vec3 light = normalize(vec3(-0.35, 0.65, 0.75));
  highp float direct = max(dot(normal, light), 0.0);
  // Light from the viewer keeps all visible faces bright enough
  highp float viewer = max(normal.z, 0.0);
  highp float shine =
      pow(max(dot(normal, normalize(light + vec3(0.0, 0.0, 1.0))), 0.0), 30.0);
  gl_FragColor = vec4(
      min(color * (0.35 + 0.35 * viewer + 0.45 * direct) + 0.2 * shine, 1.0), 1.0);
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
    color_ = part->GetColor();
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
      gl->glEnable(GL_DEPTH_TEST);
      gl->glDepthFunc(GL_LEQUAL);
      gl->glDisable(GL_BLEND);
      gl->glDisable(GL_CULL_FACE);
      program_.bind();
      program_.setUniformValue("projection", projection_);
      program_.setUniformValue("rotation", rotation_);
      // Move faces back a bit, so that the edges on them stay visible
      gl->glEnable(GL_POLYGON_OFFSET_FILL);
      gl->glPolygonOffset(1, 1);
      Draw(gl, triangles_, GL_TRIANGLES, mesh_->triangles.size(), color_, true);
      gl->glDisable(GL_POLYGON_OFFSET_FILL);
      Draw(gl, edges_, GL_LINES, mesh_->edges.size(), color_.darker(260),
           false);
      program_.release();
      gl->glDisable(GL_DEPTH_TEST);
    }
    window_->resetOpenGLState();
  }

 private:
  /**
   * @brief Compile the shaders once, and upload the mesh if it is new
   */
  bool Prepare() {
    if (!program_.isLinked()) {
      if (failed_) {
        return false;
      }
      program_.addShaderFromSourceCode(QOpenGLShader::Vertex, kVertexShader);
      program_.addShaderFromSourceCode(QOpenGLShader::Fragment,
                                       kFragmentShader);
      program_.bindAttributeLocation("position", 0);
      program_.bindAttributeLocation("normal", 1);
      failed_ = !program_.link() || !triangles_.create() || !edges_.create();
      if (failed_) {
        qWarning("Can't draw the part: %s", qPrintable(program_.log()));
        return false;
      }
    }
    if (changed_) {
      Upload(triangles_, mesh_->triangles);
      Upload(edges_, mesh_->edges);
      changed_ = false;
    }
    return true;
  }

  static void Upload(QOpenGLBuffer& buffer, const std::vector<float>& values) {
    buffer.bind();
    buffer.allocate(values.data(),
                    static_cast<int>(values.size() * sizeof(float)));
    buffer.release();
  }

  void Draw(QOpenGLFunctions* gl, QOpenGLBuffer& buffer, GLenum mode,
            std::size_t values, const QColor& color, bool shaded) {
    buffer.bind();
    program_.enableAttributeArray(0);
    program_.enableAttributeArray(1);
    program_.setAttributeBuffer(0, GL_FLOAT, 0, 3, kStride);
    program_.setAttributeBuffer(1, GL_FLOAT, kStride / 2, 3, kStride);
    program_.setUniformValue("color",
                             QVector3D(static_cast<float>(color.redF()),
                                       static_cast<float>(color.greenF()),
                                       static_cast<float>(color.blueF())));
    program_.setUniformValue("shaded", shaded ? 1.0F : 0.0F);
    gl->glDrawArrays(mode, 0, static_cast<int>(values / 6));
    program_.disableAttributeArray(0);
    program_.disableAttributeArray(1);
    buffer.release();
  }

  QQuickWindow* window_{nullptr};
  MeshPointer mesh_;
  bool changed_{false};
  bool failed_{false};
  QMatrix4x4 projection_;
  QMatrix3x3 rotation_;
  QColor color_;
  QOpenGLShaderProgram program_;
  QOpenGLBuffer triangles_{QOpenGLBuffer::VertexBuffer};
  QOpenGLBuffer edges_{QOpenGLBuffer::VertexBuffer};
};
} // namespace

PartItem::PartItem(QQuickItem* parent) : QQuickFramebufferObject(parent) {
  setAcceptedMouseButtons(Qt::LeftButton | Qt::RightButton | Qt::MiddleButton);
  // Qt Quick's y axis points down, the one of OpenGL points up
  setMirrorVertically(true);
  resetView();
}

QQuickFramebufferObject::Renderer* PartItem::createRenderer() const {
  return new PartRenderer;
}

void PartItem::SetMesh(const MeshPointer& mesh) {
  if (mesh != mesh_) {
    mesh_ = mesh;
    emit meshChanged();
    update();
  }
}

void PartItem::SetColor(const QColor& color) {
  if (color != color_) {
    color_ = color;
    emit colorChanged();
    update();
  }
}

QMatrix4x4 PartItem::GetProjection() const {
  const auto width = static_cast<float>(std::max(1.0, this->width()));
  const auto height = static_cast<float>(std::max(1.0, this->height()));
  const auto zoom = static_cast<float>(zoom_);
  QMatrix4x4 matrix;
  // Zoom the picture instead of moving closer, so the part is never cut
  matrix.translate(static_cast<float>(offset_.x()),
                   static_cast<float>(offset_.y()));
  const auto narrow = std::min(1.0F, width / height);
  matrix.scale(zoom * narrow, zoom * narrow, 1);
  matrix.perspective(kViewAngle, width / height, kDistance - 1.1F,
                     kDistance + 1.1F);
  matrix.translate(0, 0, -kDistance);
  matrix.rotate(rotation_);
  return matrix;
}

void PartItem::showFrom(double degrees_down, double degrees_right) {
  rotation_ =
      QQuaternion::fromAxisAndAngle(1, 0, 0, static_cast<float>(degrees_down)) *
      QQuaternion::fromAxisAndAngle(0, 1, 0, static_cast<float>(degrees_right));
  zoom_ = 1;
  offset_ = {};
  update();
}

void PartItem::resetView() { showFrom(25, -35); }

void PartItem::mousePressEvent(QMouseEvent* event) {
  last_position_ = event->localPos();
}

void PartItem::mouseMoveEvent(QMouseEvent* event) {
  const auto move = event->localPos() - last_position_;
  if ((event->buttons() & Qt::LeftButton) != 0) {
    constexpr float kDegreesPerPixel = 0.5F;
    rotation_ = (QQuaternion::fromAxisAndAngle(
                     1, 0, 0, static_cast<float>(move.y()) * kDegreesPerPixel) *
                 QQuaternion::fromAxisAndAngle(
                     0, 1, 0, static_cast<float>(move.x()) * kDegreesPerPixel) *
                 rotation_)
                    .normalized();
  } else {
    offset_ += ToView(event->localPos()) - ToView(last_position_);
  }
  last_position_ = event->localPos();
  update();
}

void PartItem::mouseDoubleClickEvent(QMouseEvent* /*event*/) { resetView(); }

void PartItem::wheelEvent(QWheelEvent* event) {
  const auto zoom =
      std::clamp(zoom_ * std::pow(1.0015, event->angleDelta().y()), 0.3, 60.0);
  // Keep the point below the mouse where it is
  const auto mouse = ToView(event->position());
  offset_ = mouse + (offset_ - mouse) * (zoom / zoom_);
  zoom_ = zoom;
  update();
}

QPointF PartItem::ToView(const QPointF& position) const {
  return {position.x() / width() * 2 - 1, 1 - position.y() / height() * 2};
}
} // namespace hexametric::gui
