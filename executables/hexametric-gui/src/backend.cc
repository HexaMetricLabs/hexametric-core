/**
 * @file backend.cc
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Connects the QML user interface to hexametric-core.
 * @version 0.1
 * @date 2023-05-20
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
 * @license This project is released under the  MIT license (MIT).
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */
#include "hexametric/hexametric-gui/backend.h" // for Backend

#include <hexametric/hexametric-core/interface/object_interface.h> // for Object<T, U>
#include <hexametric/hexametric-core/shapes/constants/shape.h> // for shape::k*
#include <hexametric/hexametric-core/shapes/cylinder.h>        // for Cylinder

#include <QClipboard>      // for QClipboard
#include <QGuiApplication> // for QGuiApplication
#include <cmath>           // for std::isfinite
#include <string_view>     // for std::string_view
#include <vector>          // for std::vector

namespace hexametric::gui {
namespace {
namespace materials = hexametric::core::materials;
namespace shapes = hexametric::core::shapes;

// No supported metal is lighter than this. Core still uses 10 kg/m^3 as a
// placeholder for grades without real data.
constexpr double kMinPlausibleDensity{1000.0};

struct Family {
  QString name;
  std::vector<std::string_view> grades;
};

/**
 * @brief Turn a core identifier into a label, e.g. "k194Iron" to "194 Iron"
 */
QString ToLabel(std::string_view key) {
  const auto id = QString::fromUtf8(key.data(), static_cast<int>(key.size()));
  QString label;
  int word_length = 0;
  for (int i = (id.startsWith('k') ? 1 : 0); i < id.size(); ++i) {
    const QChar c = id.at(i);
    if (!label.isEmpty()) {
      const QChar previous = label.back();
      // Keep chemical symbols such as BeCu together
      const bool new_word =
          c.isUpper() && previous.isLower() && word_length > 2;
      if (new_word || c.isDigit() != previous.isDigit()) {
        label += ' ';
        word_length = 0;
      }
    }
    label += c;
    ++word_length;
  }
  return label;
}

template <typename TMaterial>
Family MakeFamily(const char* name) {
  using SubType = typename TMaterial::SubType;
  Family family{ToLabel(name), {}};
  for (int id = static_cast<int>(SubType::kBegin);
       id < static_cast<int>(SubType::kUnspecified); ++id) {
    family.grades.push_back(
        TMaterial::kSubTypeString.at(static_cast<SubType>(id)));
  }
  return family;
}

/**
 * @brief The material families, in the order used by Backend::LoadMaterial
 */
const std::vector<Family>& Families() {
  namespace names = materials::constants::material;
  static const std::vector<Family> kFamilies{
      MakeFamily<materials::AlloyCoppers>(names::kAlloyCoppers),
      MakeFamily<materials::AlloySteels>(names::kAlloySteels),
      MakeFamily<materials::Aluminium>(names::kAluminium),
      MakeFamily<materials::Brass>(names::kBrass)};
  return kFamilies;
}

bool IsValidLength(double value) { return std::isfinite(value) && value > 0; }
} // namespace

Backend::Backend(QObject* parent) : QObject(parent) {
  LoadMaterial();
  Calculate();
}

QStringList Backend::GetShapes() const {
  return {ToLabel(shapes::constants::shape::kCylinder)};
}

QStringList Backend::GetMaterials() const {
  QStringList list;
  for (const auto& family : Families()) {
    list.push_back(family.name);
  }
  return list;
}

QStringList Backend::GetGrades() const {
  QStringList list;
  for (const auto& grade : Families().at(material_index_).grades) {
    list.push_back(ToLabel(grade));
  }
  return list;
}

void Backend::SetMaterialIndex(int index) {
  if (index == material_index_ || index < 0 ||
      index >= static_cast<int>(Families().size())) {
    return;
  }
  material_index_ = index;
  grade_index_ = 0;
  LoadMaterial();
  emit materialChanged();
  emit gradeChanged();
  Calculate();
}

void Backend::SetGradeIndex(int index) {
  if (index == grade_index_ || index < 0 ||
      index >= static_cast<int>(Families().at(material_index_).grades.size())) {
    return;
  }
  grade_index_ = index;
  LoadMaterial();
  emit gradeChanged();
  Calculate();
}

void Backend::SetRadius(double radius) {
  if (radius == radius_) {
    return;
  }
  radius_ = radius;
  emit dimensionsChanged();
  Calculate();
}

void Backend::SetLength(double length) {
  if (length == length_) {
    return;
  }
  length_ = length;
  emit dimensionsChanged();
  Calculate();
}

void Backend::copyToClipboard(const QString& text) const {
  QGuiApplication::clipboard()->setText(text);
}

void Backend::LoadMaterial() {
  const auto grade = Families().at(material_index_).grades.at(grade_index_);
  switch (material_index_) {
    case 0:
      material_ = std::make_unique<materials::AlloyCoppers>(grade);
      break;
    case 1:
      material_ = std::make_unique<materials::AlloySteels>(grade);
      break;
    case 2:
      material_ = std::make_unique<materials::Aluminium>(grade);
      break;
    default:
      material_ = std::make_unique<materials::Brass>(grade);
      break;
  }
}

void Backend::Calculate() {
  result_.clear();

  std::unique_ptr<shapes::Cylinder> shape;
  if (IsValidLength(radius_) && IsValidLength(length_)) {
    shape = std::make_unique<shapes::Cylinder>(units::length::meter_t{radius_},
                                               units::length::meter_t{length_});
    result_["volume"] = shape->GetVolume().to<double>();
    result_["surfaceArea"] = shape->GetSurfaceArea().to<double>();
  }
  result_["dimensionsValid"] = shape != nullptr;

  std::visit(
      [&](const auto& material) {
        using TMaterial =
            typename std::decay_t<decltype(material)>::element_type;
        const auto density = material->GetSpecificDensity();
        const bool valid =
            density.template to<double>() >= kMinPlausibleDensity;
        result_["materialValid"] = valid;
        if (!valid) {
          return;
        }
        result_["density"] = density.template to<double>();
        result_["meltingPoint"] =
            material->GetSpecificMeltingPoint().template to<double>();
        result_["poissonsRatio"] = material->GetSpecificPoissonsRatio();
        result_["thermalConductivity"] =
            material->GetSpecificThermalConductivity().template to<double>();
        result_["elasticModulus"] =
            material->GetSpecificModOfElasticityTension().template to<double>();
        if (shape != nullptr) {
          const core::interface::Object<shapes::Cylinder, TMaterial> object(
              shape, material);
          result_["mass"] = object.GetMass().template to<double>();
        }
      },
      material_);

  emit resultChanged();
}
} // namespace hexametric::gui
