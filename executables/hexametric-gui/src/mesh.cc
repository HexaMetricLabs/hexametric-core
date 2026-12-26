/**
 * @file mesh.cc
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Triangles and edges to draw a shape in 3D.
 *
 * @copyright Copyright (c) 2023 Supersonic Bee LLC
 * @license This project is released under the MIT license, see LICENSE.
 */
#include "hexametric/hexametric-gui/mesh.h" // for Mesh

#include <algorithm> // for std::sort
#include <cmath>     // for std::hypot
#include <tuple>     // for std::tie
#include <utility>   // for std::pair

namespace hexametric::gui {
namespace {
using core::shapes::Point;
using Loops = std::vector<std::vector<Point>>;
using Vector = std::array<double, 3>;

// ! Edges with a sharper angle than this are drawn, others look rounded.
constexpr double kSharpCosine = 0.94; // 20 degrees
// ! Angle between the lines on round faces in the wireframe.
constexpr double kWireAngle = 0.26; // 15 degrees

Vector Normal(const Vector& a, const Vector& b, const Vector& c) {
  const Vector u{b[0] - a[0], b[1] - a[1], b[2] - a[2]};
  const Vector v{c[0] - a[0], c[1] - a[1], c[2] - a[2]};
  Vector normal{u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2],
                u[0] * v[1] - u[1] * v[0]};
  const auto length = std::hypot(normal[0], normal[1], normal[2]);
  if (length > 0) {
    for (auto& value : normal) {
      value /= length;
    }
  }
  return normal;
}

/**
 * @brief Adds points in meters to a mesh
 */
class Builder {
 public:
  Builder(const Vector& low, const Vector& high)
      : mesh_(std::make_shared<Mesh>()) {
    for (int axis = 0; axis < 3; ++axis) {
      mesh_->size[axis] = high[axis] - low[axis];
      center_[axis] = (low[axis] + high[axis]) / 2;
    }
    mesh_->radius =
        std::hypot(mesh_->size[0], mesh_->size[1], mesh_->size[2]) / 2;
  }

  void AddCorner(const Vector& point, const Vector& normal) {
    Add(mesh_->triangles, point, normal);
  }

  void AddEdge(const Vector& from, const Vector& to) {
    Add(mesh_->edges, from, {});
    Add(mesh_->edges, to, {});
    AddWire(from, to);
  }

  /**
   * @brief Add a line that is only visible in the wireframe
   */
  void AddWire(const Vector& from, const Vector& to) {
    Add(mesh_->wireframe, from, {});
    Add(mesh_->wireframe, to, {});
  }

  void SetAxes(const std::array<std::array<float, 3>, 3>& axes) {
    mesh_->axes = axes;
  }

  [[nodiscard]] MeshPointer Get() const { return mesh_; }

 private:
  void Add(std::vector<float>& values, const Vector& point,
           const Vector& normal) const {
    for (int axis = 0; axis < 3; ++axis) {
      values.push_back(
          static_cast<float>((point[axis] - center_[axis]) / mesh_->radius));
    }
    for (const auto value : normal) {
      values.push_back(static_cast<float>(value));
    }
  }

  std::shared_ptr<Mesh> mesh_;
  Vector center_{};
};

bool IsInside(const Loops& loops, Point point) {
  bool inside = false;
  for (const auto& loop : loops) {
    for (std::size_t i = 0; i < loop.size(); ++i) {
      const auto a = loop[i];
      const auto b = loop[(i + 1) % loop.size()];
      if ((a.y > point.y) != (b.y > point.y) &&
          point.x < (b.x - a.x) * (point.y - a.y) / (b.y - a.y) + a.x) {
        inside = !inside;
      }
    }
  }
  return inside;
}

/**
 * @brief Turn loops so that the material is on the left side of each line
 */
void Orient(Loops& loops) {
  std::vector<bool> reverse;
  for (const auto& loop : loops) {
    Point a{};
    Point b{};
    double longest = -1;
    for (std::size_t i = 0; i < loop.size(); ++i) {
      const auto& next = loop[(i + 1) % loop.size()];
      const auto length = std::hypot(next.x - loop[i].x, next.y - loop[i].y);
      if (length > longest) {
        longest = length;
        a = loop[i];
        b = next;
      }
    }
    // A point right next to the middle of the longest line, on its left side
    reverse.push_back(!IsInside(loops, {(a.x + b.x) / 2 - (b.y - a.y) * 1e-4,
                                        (a.y + b.y) / 2 + (b.x - a.x) * 1e-4}));
  }
  for (std::size_t i = 0; i < loops.size(); ++i) {
    if (reverse[i]) {
      std::reverse(loops[i].begin(), loops[i].end());
    }
  }
}

/**
 * @brief Cut the cross-section into horizontal strips to fill it, which also
 * works for holes
 */
void AddEnds(const Loops& loops, double half, Builder& builder) {
  struct Line {
    Point low;
    Point high;
    [[nodiscard]] double At(double y) const {
      return low.x + (high.x - low.x) * (y - low.y) / (high.y - low.y);
    }
  };
  std::vector<Line> lines;
  std::vector<double> heights;
  for (const auto& loop : loops) {
    for (std::size_t i = 0; i < loop.size(); ++i) {
      auto a = loop[i];
      auto b = loop[(i + 1) % loop.size()];
      heights.push_back(a.y);
      if (a.y != b.y) {
        if (a.y > b.y) {
          std::swap(a, b);
        }
        lines.push_back({a, b});
      }
    }
  }
  std::sort(heights.begin(), heights.end());
  heights.erase(std::unique(heights.begin(), heights.end()), heights.end());
  std::sort(lines.begin(), lines.end(),
            [](const Line& l, const Line& r) { return l.low.y < r.low.y; });

  std::vector<Line> active;
  auto next = lines.begin();
  for (std::size_t i = 0; i + 1 < heights.size(); ++i) {
    const auto low = heights[i];
    const auto high = heights[i + 1];
    active.erase(
        std::remove_if(active.begin(), active.end(),
                       [&](const Line& line) { return line.high.y <= low; }),
        active.end());
    for (; next != lines.end() && next->low.y <= low; ++next) {
      active.push_back(*next);
    }
    const auto middle = (low + high) / 2;
    std::sort(active.begin(), active.end(), [&](const Line& l, const Line& r) {
      return l.At(middle) < r.At(middle);
    });
    for (std::size_t j = 0; j + 1 < active.size(); j += 2) {
      const Point corners[4] = {{active[j].At(low), low},
                                {active[j + 1].At(low), low},
                                {active[j + 1].At(high), high},
                                {active[j].At(high), high}};
      for (const int corner : {0, 1, 2, 0, 2, 3}) {
        builder.AddCorner({corners[corner].x, corners[corner].y, half},
                          {0, 0, 1});
      }
      for (const int corner : {0, 2, 1, 0, 3, 2}) {
        builder.AddCorner({corners[corner].x, corners[corner].y, -half},
                          {0, 0, -1});
      }
    }
  }
}

void AddSides(const Loops& loops, double half, Builder& builder) {
  for (const auto& loop : loops) {
    const auto count = loop.size();
    std::vector<Vector> normals;
    for (std::size_t i = 0; i < count; ++i) {
      const auto a = loop[i];
      const auto b = loop[(i + 1) % count];
      const auto length = std::max(std::hypot(b.x - a.x, b.y - a.y), 1e-300);
      normals.push_back({(b.y - a.y) / length, (a.x - b.x) / length, 0});
    }
    // Normals at the start and the end of each line, smooth at blunt corners
    auto starts = normals;
    auto ends = normals;
    double turned = 0;
    for (std::size_t i = 0; i < count; ++i) {
      const auto previous = (i + count - 1) % count;
      const auto& n = normals[previous];
      const auto& m = normals[i];
      if (n[0] * m[0] + n[1] * m[1] < kSharpCosine) {
        builder.AddEdge({loop[i].x, loop[i].y, -half},
                        {loop[i].x, loop[i].y, half});
        turned = 0;
        continue;
      }
      turned +=
          std::abs(std::asin(std::clamp(n[0] * m[1] - n[1] * m[0], -1.0, 1.0)));
      if (turned >= kWireAngle) {
        builder.AddWire({loop[i].x, loop[i].y, -half},
                        {loop[i].x, loop[i].y, half});
        turned = 0;
      }
      const auto length = std::hypot(n[0] + m[0], n[1] + m[1]);
      starts[i] = {(n[0] + m[0]) / length, (n[1] + m[1]) / length, 0};
      ends[previous] = starts[i];
    }
    for (std::size_t i = 0; i < count; ++i) {
      const auto a = loop[i];
      const auto b = loop[(i + 1) % count];
      builder.AddCorner({a.x, a.y, -half}, starts[i]);
      builder.AddCorner({b.x, b.y, -half}, ends[i]);
      builder.AddCorner({b.x, b.y, half}, ends[i]);
      builder.AddCorner({a.x, a.y, -half}, starts[i]);
      builder.AddCorner({b.x, b.y, half}, ends[i]);
      builder.AddCorner({a.x, a.y, half}, starts[i]);
      builder.AddEdge({a.x, a.y, half}, {b.x, b.y, half});
      builder.AddEdge({a.x, a.y, -half}, {b.x, b.y, -half});
    }
  }
}
} // namespace

MeshPointer MakeMesh(const core::shapes::ExtrudedShape& shape) {
  auto loops = shape.GetSection().outline;
  const auto half = shape.GetLength().to<double>() / 2;
  Vector low{INFINITY, INFINITY, -half};
  Vector high{-INFINITY, -INFINITY, half};
  for (const auto& loop : loops) {
    for (const auto& point : loop) {
      low = {std::min(low[0], point.x), std::min(low[1], point.y), -half};
      high = {std::max(high[0], point.x), std::max(high[1], point.y), half};
    }
  }
  Orient(loops);
  Builder builder(low, high);
  AddEnds(loops, half, builder);
  AddSides(loops, half, builder);
  return builder.Get();
}

MeshPointer MakeMesh(const core::shapes::StlShape& shape) {
  std::vector<Vector> corners;
  corners.reserve(shape.GetCorners().size());
  for (const auto& corner : shape.GetCorners()) {
    corners.push_back({corner[0], corner[2], -corner[1]});
  }
  Vector low = corners.at(0);
  Vector high = corners.at(0);
  for (const auto& corner : corners) {
    for (int axis = 0; axis < 3; ++axis) {
      low[axis] = std::min(low[axis], corner[axis]);
      high[axis] = std::max(high[axis], corner[axis]);
    }
  }

  struct Edge {
    Vector from;
    Vector to;
    Vector normal;
  };
  Builder builder(low, high);
  builder.SetAxes({{{1, 0, 0}, {0, 0, -1}, {0, 1, 0}}});
  std::vector<Edge> edges;
  edges.reserve(corners.size());
  for (std::size_t i = 0; i < corners.size(); i += 3) {
    const auto normal = Normal(corners[i], corners[i + 1], corners[i + 2]);
    for (int j = 0; j < 3; ++j) {
      const auto& a = corners[i + j];
      const auto& b = corners[i + (j + 1) % 3];
      builder.AddCorner(a, normal);
      edges.push_back({std::min(a, b), std::max(a, b), normal});
    }
  }
  std::sort(edges.begin(), edges.end(), [](const Edge& a, const Edge& b) {
    return std::tie(a.from, a.to) < std::tie(b.from, b.to);
  });
  for (std::size_t i = 0; i + 1 < edges.size(); ++i) {
    const auto& a = edges[i];
    const auto& b = edges[i + 1];
    if (a.from == b.from && a.to == b.to) {
      if (a.normal[0] * b.normal[0] + a.normal[1] * b.normal[1] +
              a.normal[2] * b.normal[2] <
          kSharpCosine) {
        builder.AddEdge(a.from, a.to);
      } else {
        builder.AddWire(a.from, a.to);
      }
      ++i;
    }
  }
  return builder.Get();
}
} // namespace hexametric::gui
