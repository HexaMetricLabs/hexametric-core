/**
 * @file dxf_section.cc
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Cross-sections from DXF drawings.
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
 * @license This project is released under the MIT license, see LICENSE.
 */
#include "hexametric/hexametric-core/shapes/dxf_section.h" // for ReadDxfSection

#include <algorithm> // for std::sort
#include <charconv>  // for std::from_chars
#include <cmath>     // for std::atan
#include <limits>    // for std::numeric_limits
#include <map>       // for std::map
#include <numeric>   // for std::iota
#include <set>       // for std::set
#include <sstream>   // for std::ostringstream
#include <stdexcept> // for std::invalid_argument
#include <string>    // for std::string
#include <utility>   // for std::move
#include <vector>    // for std::vector

#include "open_file.h" // for OpenFile

namespace hexametric::core::shapes {
namespace {
constexpr double kPi = 3.14159265358979323846;

// ! Lines per full turn, only used for drawing and to find holes.
constexpr int kLinesPerTurn = 128;

[[noreturn]] void Fail(const std::string& message) {
  throw std::invalid_argument("DXF drawing: " + message);
}

/**
 * @brief A line of the file with its group code
 */
struct Group {
  int code;
  std::string value;
};

struct Entity {
  std::string type;
  std::vector<Group> groups;
};

struct Drawing {
  std::vector<Entity> entities;
  int unit_code = 0;
};

/**
 * @brief A line or curve. Drawing units are used until the end.
 */
struct Edge {
  // ! From start to end, curves are approximated.
  std::vector<Point> points;
  double length;
  // ! Exact area between the curve and the straight line from start to end,
  // ! positive if the curve turns left.
  double curve_area;
};

struct Loop {
  std::vector<Point> outline;
  double area;
  Point low;
  Point high;
};

std::string Trim(const std::string& text) {
  const auto begin = text.find_first_not_of(" \t\r");
  return begin == std::string::npos
             ? ""
             : text.substr(begin, text.find_last_not_of(" \t\r") - begin + 1);
}

template <typename T>
T ToNumber(const std::string& text) {
  T number{};
  const auto* begin = text.data() + (!text.empty() && text[0] == '+' ? 1 : 0);
  const auto* end = text.data() + text.size();
  const auto result = std::from_chars(begin, end, number);
  if (result.ec != std::errc() || result.ptr != end) {
    Fail("invalid number \"" + text.substr(0, 40) + "\"");
  }
  return number;
}

double ToDouble(const std::string& text) {
  const auto number = ToNumber<double>(text);
  if (!std::isfinite(number)) {
    Fail("invalid number \"" + text + "\"");
  }
  return number;
}

Drawing ReadGroups(std::istream& stream) {
  Drawing drawing;
  std::string code_line;
  std::string value;
  std::string section;
  std::string variable;
  bool section_starts = false;
  bool has_entities = false;
  bool ended = false;
  while (!ended && std::getline(stream, code_line)) {
    if (code_line.rfind("AutoCAD Binary DXF", 0) == 0) {
      Fail("binary files aren't supported, save it as text (ASCII)");
    }
    if (!std::getline(stream, value)) {
      break;
    }
    const auto code = ToNumber<int>(Trim(code_line));
    value = Trim(value);
    if (code == 0) {
      section_starts = value == "SECTION";
      if (value == "ENDSEC" || section_starts) {
        section.clear();
      } else if (value == "EOF") {
        ended = true;
      } else if (section == "ENTITIES") {
        drawing.entities.push_back({value, {}});
      }
    } else if (section_starts && code == 2) {
      section = value;
      section_starts = false;
      has_entities = has_entities || section == "ENTITIES";
    } else if (section == "HEADER") {
      if (code == 9) {
        variable = value;
      } else if (variable == "$INSUNITS" && code == 70) {
        drawing.unit_code = ToNumber<int>(value);
      }
    } else if (section == "ENTITIES" && !drawing.entities.empty()) {
      drawing.entities.back().groups.push_back({code, value});
    }
  }
  if (!has_entities || !ended) {
    Fail("the file isn't a complete DXF file");
  }
  return drawing;
}

double UnitInMeters(int code, double fallback) {
  static const std::map<int, double> kUnits = {
      {1, 0.0254},  {2, 0.3048},  {4, 1e-3},    {5, 1e-2},  {6, 1},
      {8, 2.54e-8}, {9, 2.54e-5}, {10, 0.9144}, {13, 1e-6}, {14, 0.1}};
  if (code == 0) {
    return fallback;
  }
  const auto unit = kUnits.find(code);
  if (unit == kUnits.end()) {
    Fail("unsupported unit, $INSUNITS is " + std::to_string(code));
  }
  return unit->second;
}

double Get(const Entity& entity, int code, double fallback) {
  for (const auto& group : entity.groups) {
    if (group.code == code) {
      return ToDouble(group.value);
    }
  }
  return fallback;
}

double Get(const Entity& entity, int code) {
  const auto value =
      Get(entity, code, std::numeric_limits<double>::quiet_NaN());
  if (std::isnan(value)) {
    Fail(entity.type + " has no value for group " + std::to_string(code));
  }
  return value;
}

int GetFlags(const Entity& entity) {
  for (const auto& group : entity.groups) {
    if (group.code == 70) {
      return ToNumber<int>(group.value);
    }
  }
  return 0;
}

/**
 * @brief 1 if the entity is seen from above, -1 if it is seen from below
 */
double Side(const Entity& entity) {
  const auto z = Get(entity, 230, 1);
  if (std::abs(Get(entity, 210, 0)) > 1e-6 ||
      std::abs(Get(entity, 220, 0)) > 1e-6 ||
      std::abs(std::abs(z) - 1) > 1e-6) {
    Fail(entity.type + " isn't drawn in the XY plane");
  }
  return z > 0 ? 1 : -1;
}

double Distance(Point a, Point b) { return std::hypot(b.x - a.x, b.y - a.y); }

/**
 * @brief Points of a curve, `sweep` is only used to choose their number
 */
template <typename Curve>
std::vector<Point> Trace(Curve curve, double sweep) {
  const int count = std::max(
      2,
      static_cast<int>(std::ceil(std::abs(sweep) / (2 * kPi) * kLinesPerTurn)));
  std::vector<Point> points;
  for (int i = 0; i <= count; ++i) {
    points.push_back(curve(static_cast<double>(i) / count));
  }
  return points;
}

Edge MakeLine(Point start, Point end) {
  return {{start, end}, Distance(start, end), 0};
}

Edge MakeArc(Point center, double radius, double start, double sweep) {
  return {Trace(
              [&](double t) {
                const auto angle = start + sweep * t;
                return Point{center.x + radius * std::cos(angle),
                             center.y + radius * std::sin(angle)};
              },
              sweep),
          radius * std::abs(sweep),
          radius * radius * (sweep - std::sin(sweep)) / 2};
}

/**
 * @brief Polyline segment, bulge is the tangent of a quarter of the arc angle
 */
Edge MakeBulge(Point start, Point end, double bulge) {
  if (bulge == 0) {
    return MakeLine(start, end);
  }
  const auto sweep = 4 * std::atan(bulge);
  const auto chord = Distance(start, end);
  const auto radius = chord / (2 * std::abs(std::sin(sweep / 2)));
  // Distance from the chord to the center as a part of the chord length
  const auto offset = (1 / bulge - bulge) / 4;
  const Point center{(start.x + end.x) / 2 - (end.y - start.y) * offset,
                     (start.y + end.y) / 2 + (end.x - start.x) * offset};
  auto edge =
      MakeArc(center, radius,
              std::atan2(start.y - center.y, start.x - center.x), sweep);
  edge.points.front() = start;
  edge.points.back() = end;
  return edge;
}

/**
 * @brief Counterclockwise angle from start to end, a full turn if they are
 * equal
 */
double Sweep(double start, double end) {
  auto sweep = std::fmod(end - start, 2 * kPi);
  if (sweep < 1e-9) {
    sweep += 2 * kPi;
  }
  return sweep;
}

Edge MakeEllipse(const Entity& entity) {
  const auto side = Side(entity);
  const Point center{Get(entity, 10), Get(entity, 20)};
  const Point major{Get(entity, 11), Get(entity, 21)};
  const auto ratio = Get(entity, 40);
  const auto start = Get(entity, 41, 0);
  const auto sweep = Sweep(start, Get(entity, 42, 2 * kPi));
  const Point minor{-major.y * ratio * side, major.x * ratio * side};
  const auto size = std::hypot(major.x, major.y);
  if (!(size > 0) || !(ratio > 0)) {
    Fail("ELLIPSE has no size");
  }
  // Simpson's rule, there is no closed formula for the length
  constexpr int kSteps = 2000;
  double length = 0;
  for (int i = 0; i <= kSteps; ++i) {
    const auto t = start + sweep * i / kSteps;
    const auto weight = i == 0 || i == kSteps ? 1 : i % 2 == 1 ? 4 : 2;
    length += weight * std::hypot(std::sin(t), ratio * std::cos(t));
  }
  length *= size * sweep / kSteps / 3;
  return {Trace(
              [&](double t) {
                const auto c = std::cos(start + sweep * t);
                const auto s = std::sin(start + sweep * t);
                return Point{center.x + major.x * c + minor.x * s,
                             center.y + major.y * c + minor.y * s};
              },
              sweep),
          length, side * size * size * ratio * (sweep - std::sin(sweep)) / 2};
}

struct PolylineVertex {
  Point point;
  double bulge;
};

/**
 * @brief Add the segments of a polyline
 */
void AddPolyline(const std::vector<PolylineVertex>& vertices, bool closed,
                 double side, std::vector<Edge>& edges) {
  const auto count = vertices.size();
  for (std::size_t i = 0; i + (closed ? 0 : 1) < count; ++i) {
    auto start = vertices[i].point;
    auto end = vertices[(i + 1) % count].point;
    start.x *= side;
    end.x *= side;
    edges.push_back(MakeBulge(start, end, vertices[i].bulge * side));
  }
}

std::vector<Edge> MakeEdges(const std::vector<Entity>& entities) {
  static const std::set<std::string> kIgnored = {
      "TEXT",   "MTEXT", "DIMENSION", "LEADER",   "MULTILEADER",
      "ATTDEF", "POINT", "HATCH",     "VIEWPORT", "TOLERANCE"};
  std::vector<Edge> edges;
  for (std::size_t i = 0; i < entities.size(); ++i) {
    const auto& entity = entities[i];
    const auto& type = entity.type;
    // Lines on this layer are never printed
    const bool hidden = std::any_of(
        entity.groups.begin(), entity.groups.end(), [](const Group& group) {
          return group.code == 8 &&
                 (group.value == "DEFPOINTS" || group.value == "Defpoints");
        });
    // Group 67 marks the page layout instead of the model
    const bool skip =
        hidden || Get(entity, 67, 0) != 0 || kIgnored.count(type) != 0;

    if (type == "POLYLINE") {
      const auto flags = GetFlags(entity);
      std::vector<PolylineVertex> vertices;
      for (++i; i < entities.size() && entities[i].type == "VERTEX"; ++i) {
        // Flag 16 marks control points that aren't part of the line
        if ((GetFlags(entities[i]) & 16) == 0) {
          vertices.push_back({{Get(entities[i], 10), Get(entities[i], 20)},
                              Get(entities[i], 42, 0)});
        }
      }
      if (i == entities.size() || entities[i].type != "SEQEND") {
        Fail("POLYLINE has no end");
      }
      if (skip) {
        continue;
      }
      if ((flags & (8 | 16 | 64)) != 0) {
        Fail("3D polylines and meshes aren't supported");
      }
      AddPolyline(vertices, (flags & 1) != 0, Side(entity), edges);
    } else if (skip) {
      continue;
    } else if (type == "LINE") {
      if (std::abs(Get(entity, 30, 0) - Get(entity, 31, 0)) > 1e-6) {
        Fail("LINE isn't drawn in the XY plane");
      }
      edges.push_back(MakeLine({Get(entity, 10), Get(entity, 20)},
                               {Get(entity, 11), Get(entity, 21)}));
    } else if (type == "CIRCLE" || type == "ARC") {
      const auto side = Side(entity);
      const auto radius = Get(entity, 40);
      if (!(radius > 0)) {
        Fail(type + " has no radius");
      }
      double start = 0;
      double sweep = 2 * kPi;
      if (type == "ARC") {
        start = Get(entity, 50) * kPi / 180;
        sweep = Sweep(start, Get(entity, 51) * kPi / 180);
      }
      edges.push_back(MakeArc({Get(entity, 10) * side, Get(entity, 20)}, radius,
                              side > 0 ? start : kPi - start, sweep * side));
    } else if (type == "ELLIPSE") {
      edges.push_back(MakeEllipse(entity));
    } else if (type == "LWPOLYLINE") {
      std::vector<PolylineVertex> vertices;
      for (const auto& [code, value] : entity.groups) {
        if (code == 10) {
          vertices.push_back({{ToDouble(value), 0}, 0});
        } else if (!vertices.empty() && code == 20) {
          vertices.back().point.y = ToDouble(value);
        } else if (!vertices.empty() && code == 42) {
          vertices.back().bulge = ToDouble(value);
        }
      }
      AddPolyline(vertices, (GetFlags(entity) & 1) != 0, Side(entity), edges);
    } else {
      Fail(type +
           " isn't supported. Convert the outline to lines, arcs or polylines"
           " (explode blocks)");
    }
  }
  return edges;
}

std::string ToText(Point point) {
  std::ostringstream text;
  text << point.x << ", " << point.y;
  return text.str();
}

/**
 * @brief Give endpoints that are closer than the tolerance the same number
 */
std::vector<std::size_t> JoinEndpoints(const std::vector<Point>& points,
                                       double tolerance) {
  std::vector<std::size_t> order(points.size());
  std::iota(order.begin(), order.end(), 0);
  auto node = order;
  const auto root = [&node](std::size_t i) {
    while (node[i] != i) {
      i = node[i] = node[node[i]];
    }
    return i;
  };
  std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
    return points[a].x < points[b].x;
  });
  for (std::size_t i = 0; i < order.size(); ++i) {
    for (auto j = i + 1; j < order.size() &&
                         points[order[j]].x - points[order[i]].x <= tolerance;
         ++j) {
      if (Distance(points[order[i]], points[order[j]]) <= tolerance) {
        node[root(order[i])] = root(order[j]);
      }
    }
  }
  for (std::size_t i = 0; i < node.size(); ++i) {
    node[i] = root(i);
  }
  return node;
}

/**
 * @brief Connect the edges to closed loops, whatever their order and direction
 */
std::vector<Loop> MakeLoops(const std::vector<Edge>& edges, double tolerance) {
  // The ends of edge i are 2i and 2i + 1
  std::vector<Point> ends;
  for (const auto& edge : edges) {
    ends.push_back(edge.points.front());
    ends.push_back(edge.points.back());
  }
  const auto node = JoinEndpoints(ends, tolerance);
  std::vector<std::vector<std::size_t>> ends_at(ends.size());
  for (std::size_t i = 0; i < ends.size(); ++i) {
    ends_at[node[i]].push_back(i);
  }
  for (const auto& at : ends_at) {
    if (at.size() == 1) {
      Fail("the outline is open at " + ToText(ends[at[0]]));
    }
    if (at.size() > 2) {
      Fail("more than two lines meet, or a line is drawn twice, at " +
           ToText(ends[at[0]]));
    }
  }

  std::vector<Loop> loops;
  std::vector<bool> used(edges.size());
  for (std::size_t first = 0; first < edges.size(); ++first) {
    if (used[first]) {
      continue;
    }
    Loop loop{{}, 0, {}, {}};
    const auto origin = ends[2 * first];
    auto start = 2 * first;
    do {
      const auto& edge = edges[start / 2];
      used[start / 2] = true;
      const bool reversed = start % 2 == 1;
      auto points = edge.points;
      if (reversed) {
        std::reverse(points.begin(), points.end());
      }
      const auto a = points.front();
      const auto b = points.back();
      loop.area += ((a.x - origin.x) * (b.y - origin.y) -
                    (b.x - origin.x) * (a.y - origin.y)) /
                   2;
      loop.area += reversed ? -edge.curve_area : edge.curve_area;
      loop.outline.insert(loop.outline.end(), points.begin(), points.end() - 1);
      // Go on with the edge that shares the end of this one
      const auto end = start ^ 1U;
      const auto& at = ends_at[node[end]];
      start = at[0] == end ? at[1] : at[0];
    } while (!used[start / 2]);

    loop.area = std::abs(loop.area);
    loop.low = loop.high = loop.outline[0];
    for (const auto& point : loop.outline) {
      loop.low = {std::min(loop.low.x, point.x), std::min(loop.low.y, point.y)};
      loop.high = {std::max(loop.high.x, point.x),
                   std::max(loop.high.y, point.y)};
    }
    loops.push_back(std::move(loop));
  }
  return loops;
}

/**
 * @brief Fail if lines cross, there is no clear inside then
 */
void CheckCrossings(const std::vector<Loop>& loops) {
  struct Line {
    Point a;
    Point b;
  };
  std::vector<Line> lines;
  for (const auto& loop : loops) {
    for (std::size_t i = 0; i < loop.outline.size(); ++i) {
      auto a = loop.outline[i];
      auto b = loop.outline[(i + 1) % loop.outline.size()];
      if (b.x < a.x) {
        std::swap(a, b);
      }
      lines.push_back({a, b});
    }
  }
  std::sort(lines.begin(), lines.end(),
            [](const Line& l, const Line& r) { return l.a.x < r.a.x; });
  const auto turn = [](Point a, Point b, Point c) {
    const auto left = (b.x - a.x) * (c.y - a.y);
    const auto right = (b.y - a.y) * (c.x - a.x);
    // Lines that only touch give a tiny value because of rounding
    return std::abs(left - right) <= 1e-9 * (std::abs(left) + std::abs(right))
               ? 0
           : left > right ? 1
                          : -1;
  };
  std::vector<Line> active;
  for (const auto& line : lines) {
    active.erase(
        std::remove_if(active.begin(), active.end(),
                       [&](const Line& other) { return other.b.x < line.a.x; }),
        active.end());
    for (const auto& other : active) {
      if (turn(line.a, line.b, other.a) * turn(line.a, line.b, other.b) < 0 &&
          turn(other.a, other.b, line.a) * turn(other.a, other.b, line.b) < 0) {
        Fail("lines cross near " + ToText(line.a));
      }
    }
    active.push_back(line);
  }
}

bool IsInside(Point point, const Loop& loop) {
  if (point.x < loop.low.x || point.x > loop.high.x || point.y < loop.low.y ||
      point.y > loop.high.y) {
    return false;
  }
  bool inside = false;
  const auto count = loop.outline.size();
  for (std::size_t i = 0; i < count; ++i) {
    const auto a = loop.outline[i];
    const auto b = loop.outline[(i + 1) % count];
    if ((a.y > point.y) != (b.y > point.y) &&
        point.x < (b.x - a.x) * (point.y - a.y) / (b.y - a.y) + a.x) {
      inside = !inside;
    }
  }
  return inside;
}
} // namespace

Section ReadDxfSection(const std::filesystem::path& file,
                       units::length::meter_t unit) {
  auto stream = OpenFile(file);
  return ReadDxfSection(stream, unit);
}

std::optional<units::length::meter_t> ReadDxfUnit(
    const std::filesystem::path& file) {
  auto stream = OpenFile(file);
  const auto code = ReadGroups(stream).unit_code;
  if (code == 0) {
    return std::nullopt;
  }
  return units::length::meter_t{UnitInMeters(code, 1)};
}

Section ReadDxfSection(std::istream& stream, units::length::meter_t unit) {
  const auto drawing = ReadGroups(stream);
  const auto scale = UnitInMeters(drawing.unit_code, unit.to<double>());
  if (!std::isfinite(scale) || scale <= 0) {
    throw std::invalid_argument("The unit must be above 0");
  }
  auto edges = MakeEdges(drawing.entities);

  Point low{INFINITY, INFINITY};
  Point high{-INFINITY, -INFINITY};
  for (const auto& edge : edges) {
    for (const auto& point : edge.points) {
      low = {std::min(low.x, point.x), std::min(low.y, point.y)};
      high = {std::max(high.x, point.x), std::max(high.y, point.y)};
    }
  }
  // CAD programs round coordinates, so ends don't always match exactly
  const auto tolerance = std::max(high.x - low.x, high.y - low.y) * 1e-5;
  edges.erase(std::remove_if(
                  edges.begin(), edges.end(),
                  [&](const Edge& edge) { return edge.length <= tolerance; }),
              edges.end());
  if (edges.empty()) {
    Fail("there is no outline");
  }

  const auto loops = MakeLoops(edges, tolerance);
  CheckCrossings(loops);
  double area = 0;
  for (std::size_t i = 0; i < loops.size(); ++i) {
    int depth = 0;
    for (std::size_t j = 0; j < loops.size(); ++j) {
      if (i == j) {
        continue;
      }
      if (Distance(loops[i].low, loops[j].low) <= tolerance &&
          Distance(loops[i].high, loops[j].high) <= tolerance &&
          std::abs(loops[i].area - loops[j].area) <= loops[i].area * 1e-4) {
        Fail("an outline is drawn twice near " + ToText(loops[i].low));
      }
      depth += IsInside(loops[i].outline[0], loops[j]) ? 1 : 0;
    }
    area += depth % 2 == 0 ? loops[i].area : -loops[i].area;
  }

  Section section;
  double perimeter = 0;
  for (const auto& edge : edges) {
    perimeter += edge.length;
  }
  section.area = units::area::square_meter_t{area * scale * scale};
  section.perimeter = units::length::meter_t{perimeter * scale};
  for (const auto& loop : loops) {
    auto& outline = section.outline.emplace_back();
    for (const auto& point : loop.outline) {
      outline.push_back({(point.x - low.x) * scale, (point.y - low.y) * scale});
    }
  }
  return section;
}
} // namespace hexametric::core::shapes
