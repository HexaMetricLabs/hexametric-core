/**
 * @file stl_shape.cc
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Shapes from STL files.
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
 * @license This project is released under the MIT license, see LICENSE.
 */
#include "hexametric/hexametric-core/shapes/stl_shape.h" // for StlShape

#include <algorithm> // for std::sort
#include <cctype>    // for std::tolower
#include <charconv>  // for std::from_chars
#include <cmath>     // for std::sqrt
#include <cstdint>   // for std::uint32_t
#include <cstring>   // for std::memcpy
#include <iterator>  // for std::istreambuf_iterator
#include <sstream>   // for std::istringstream
#include <stdexcept> // for std::invalid_argument
#include <string>    // for std::string
#include <tuple>     // for std::tie
#include <utility>   // for std::move
#include <vector>    // for std::vector

#include "open_file.h" // for OpenFile

namespace hexametric::core::shapes {
namespace {
using Vertex = std::array<double, 3>;

constexpr std::size_t kHeaderSize = 84;
constexpr std::size_t kTriangleSize = 50;

std::uint32_t ReadUint32(const std::string& data, std::size_t position) {
  std::uint32_t value = 0;
  for (int i = 3; i >= 0; --i) {
    value = value << 8 | static_cast<unsigned char>(data[position + i]);
  }
  return value;
}

bool IsBinary(const std::string& data) {
  // Binary files can start with "solid" too, so only the size is reliable
  return data.size() >= kHeaderSize &&
         data.size() ==
             kHeaderSize + kTriangleSize * std::uint64_t{ReadUint32(data, 80)};
}

/**
 * @brief Three vertices for each triangle
 */
std::vector<Vertex> ReadBinary(const std::string& data) {
  std::vector<Vertex> vertices;
  vertices.reserve((data.size() - kHeaderSize) / kTriangleSize * 3);
  for (auto triangle = kHeaderSize; triangle < data.size();
       triangle += kTriangleSize) {
    // The normal comes first and isn't needed
    for (int i = 3; i < 12; i += 3) {
      Vertex vertex{};
      for (int axis = 0; axis < 3; ++axis) {
        const auto bits = ReadUint32(data, triangle + 4 * (i + axis));
        float value = 0;
        std::memcpy(&value, &bits, sizeof(value));
        vertex[axis] = value;
      }
      vertices.push_back(vertex);
    }
  }
  return vertices;
}

std::vector<Vertex> ReadText(const std::string& data) {
  std::vector<Vertex> vertices;
  std::istringstream stream(data);
  std::string line;
  while (std::getline(stream, line)) {
    std::istringstream words(line);
    std::string word;
    words >> word;
    for (auto& c : word) {
      c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    if (word == "endfacet" && vertices.size() % 3 != 0) {
      throw std::invalid_argument(
          "The STL file has a face with other than 3 corners");
    }
    if (word != "vertex") {
      continue;
    }
    Vertex vertex{};
    for (auto& value : vertex) {
      words >> word;
      const auto* begin = word.data() + (word[0] == '+' ? 1 : 0);
      const auto* end = word.data() + word.size();
      const auto result = std::from_chars(begin, end, value);
      if (!words || result.ec != std::errc() || result.ptr != end) {
        throw std::invalid_argument("The STL file has an invalid vertex: " +
                                    line);
      }
    }
    vertices.push_back(vertex);
  }
  return vertices;
}

/**
 * @brief Check that each edge has a neighbor that runs the other way
 */
bool IsClosed(const std::vector<Vertex>& vertices) {
  auto unique = vertices;
  std::sort(unique.begin(), unique.end());
  unique.erase(std::unique(unique.begin(), unique.end()), unique.end());
  std::vector<std::size_t> index;
  index.reserve(vertices.size());
  for (const auto& vertex : vertices) {
    index.push_back(std::lower_bound(unique.begin(), unique.end(), vertex) -
                    unique.begin());
  }

  struct Edge {
    std::size_t from;
    std::size_t to;
    int direction;
  };
  std::vector<Edge> edges;
  edges.reserve(vertices.size());
  for (std::size_t i = 0; i < index.size(); ++i) {
    const auto from = index[i];
    const auto to = index[i % 3 == 2 ? i - 2 : i + 1];
    if (from != to) {
      edges.push_back(
          {std::min(from, to), std::max(from, to), from < to ? 1 : -1});
    }
  }
  std::sort(edges.begin(), edges.end(), [](const Edge& a, const Edge& b) {
    return std::tie(a.from, a.to) < std::tie(b.from, b.to);
  });
  for (std::size_t i = 0; i < edges.size();) {
    const auto first = edges[i];
    int balance = 0;
    for (; i < edges.size() && edges[i].from == first.from &&
           edges[i].to == first.to;
         ++i) {
      balance += edges[i].direction;
    }
    if (balance != 0) {
      return false;
    }
  }
  return true;
}
} // namespace

StlShape::StlShape(const std::filesystem::path& file,
                   units::length::meter_t unit) {
  auto stream = OpenFile(file);
  Read(stream, unit.to<double>());
}

StlShape::StlShape(std::istream& stream, units::length::meter_t unit) {
  Read(stream, unit.to<double>());
}

void StlShape::Read(std::istream& stream, double unit) {
  if (!std::isfinite(unit) || unit <= 0) {
    throw std::invalid_argument("The unit must be above 0");
  }
  const std::string data{std::istreambuf_iterator<char>(stream), {}};
  auto vertices = IsBinary(data) ? ReadBinary(data) : ReadText(data);
  if (vertices.empty() || vertices.size() % 3 != 0) {
    throw std::invalid_argument("This isn't a complete STL file");
  }
  auto low = vertices[0];
  auto high = vertices[0];
  for (const auto& vertex : vertices) {
    for (int axis = 0; axis < 3; ++axis) {
      if (!std::isfinite(vertex[axis])) {
        throw std::invalid_argument("The STL file has an invalid vertex");
      }
      low[axis] = std::min(low[axis], vertex[axis]);
      high[axis] = std::max(high[axis], vertex[axis]);
    }
  }
  if (!IsClosed(vertices)) {
    throw std::invalid_argument(
        "The STL model isn't closed, or some faces point the wrong way. Repair "
        "it in the program that made it");
  }

  // Relative to a corner of the model, to stay exact far from the origin
  for (auto& vertex : vertices) {
    for (int axis = 0; axis < 3; ++axis) {
      vertex[axis] = (vertex[axis] - low[axis]) * unit;
    }
  }

  double volume = 0;
  double area = 0;
  for (std::size_t i = 0; i < vertices.size(); i += 3) {
    const auto* p = &vertices[i];
    Vertex a{};
    Vertex b{};
    for (int axis = 0; axis < 3; ++axis) {
      a[axis] = p[1][axis] - p[0][axis];
      b[axis] = p[2][axis] - p[0][axis];
    }
    const Vertex cross{a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2],
                       a[0] * b[1] - a[1] * b[0]};
    area += std::sqrt(cross[0] * cross[0] + cross[1] * cross[1] +
                      cross[2] * cross[2]) /
            2;
    // Tetrahedron between the triangle and the corner
    volume +=
        (p[0][0] * cross[0] + p[0][1] * cross[1] + p[0][2] * cross[2]) / 6;
  }
  if (volume < 0) {
    // All faces point inwards, so turn them around
    volume = -volume;
    for (std::size_t i = 0; i < vertices.size(); i += 3) {
      std::swap(vertices[i + 1], vertices[i + 2]);
    }
  }
  double box = 1;
  for (int axis = 0; axis < 3; ++axis) {
    const auto size = (high[axis] - low[axis]) * unit;
    size_[axis] = units::length::meter_t{size};
    box *= size;
  }
  if (!(volume > box * 1e-12)) {
    throw std::invalid_argument("The STL model has no volume");
  }
  volume_ = units::volume::cubic_meter_t{volume};
  surface_area_ = units::area::square_meter_t{area};
  corners_ = std::move(vertices);
}
} // namespace hexametric::core::shapes
