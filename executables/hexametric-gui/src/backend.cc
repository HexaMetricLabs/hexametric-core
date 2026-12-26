/**
 * @file backend.cc
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Connects the QML user interface to hexametric-core.
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
 * @license This project is released under the MIT license, see LICENSE.
 */
#include "hexametric/hexametric-gui/backend.h" // for Backend

#include <hexametric/hexametric-core/interface/object_interface.h> // for Object
#include <hexametric/hexametric-core/shapes/shape_types.h> // for ShapeTypes

#include <QClipboard>      // for QClipboard
#include <QGuiApplication> // for QGuiApplication
#include <exception>       // for std::exception
#include <string_view>     // for std::string_view

namespace hexametric::gui {
namespace {
namespace materials = hexametric::core::materials;
namespace shapes = hexametric::core::shapes;

QString ToQString(std::string_view text) {
  return QString::fromUtf8(text.data(), static_cast<int>(text.size()));
}

QVariantList ToVariant(const std::vector<std::vector<shapes::Point>>& outline) {
  QVariantList loops;
  for (const auto& loop : outline) {
    QVariantList points;
    for (const auto& point : loop) {
      points.push_back(QVariantMap{{"x", point.x}, {"y", point.y}});
    }
    // The outer list needs a QVariant, or Qt would join both lists
    loops.push_back(QVariant(points));
  }
  return loops;
}
} // namespace

Backend::Backend(QObject* parent) : QObject(parent) {
  LoadDefaultDimensions();
  LoadGrades();
  Calculate();
}

QStringList Backend::GetShapes() const {
  QStringList names;
  for (const auto& type : shapes::ShapeTypes()) {
    names.push_back(ToQString(type.name));
  }
  return names;
}

void Backend::SetShapeIndex(int index) {
  if (index == shape_index_ || index < 0 ||
      index >= static_cast<int>(shapes::ShapeTypes().size())) {
    return;
  }
  shape_index_ = index;
  LoadDefaultDimensions();
  emit shapeChanged();
  Calculate();
}

QVariantList Backend::GetDimensions() const {
  QVariantList list;
  const auto& dimensions = shapes::ShapeTypes().at(shape_index_).dimensions;
  for (std::size_t i = 0; i < dimensions.size(); ++i) {
    list.push_back(QVariantMap{{"name", ToQString(dimensions[i].name)},
                               {"meters", dimensions_.at(i)}});
  }
  return list;
}

void Backend::setDimension(int index, double meters) {
  if (index < 0 || index >= static_cast<int>(dimensions_.size())) {
    return;
  }
  dimensions_[index] = meters;
  Calculate();
}

QStringList Backend::GetMaterials() const {
  QStringList names;
  for (const auto& family : materials::MaterialFamilies()) {
    names.push_back(ToQString(family));
  }
  return names;
}

void Backend::SetMaterialIndex(int index) {
  if (index == material_index_ || index < 0 ||
      index >= static_cast<int>(materials::MaterialFamilies().size())) {
    return;
  }
  material_index_ = index;
  grade_index_ = 0;
  LoadGrades();
  emit materialChanged();
  emit gradeChanged();
  Calculate();
}

QStringList Backend::GetGrades() const {
  QStringList names;
  for (const auto& material : grades_) {
    names.push_back(ToQString(material.grade));
  }
  return names;
}

void Backend::SetGradeIndex(int index) {
  if (index == grade_index_ || index < 0 ||
      index >= static_cast<int>(grades_.size())) {
    return;
  }
  grade_index_ = index;
  emit gradeChanged();
  Calculate();
}

void Backend::copyToClipboard(const QString& text) const {
  QGuiApplication::clipboard()->setText(text);
}

void Backend::LoadDefaultDimensions() {
  dimensions_.clear();
  for (const auto& dimension :
       shapes::ShapeTypes().at(shape_index_).dimensions) {
    dimensions_.push_back(dimension.default_value.to<double>());
  }
}

void Backend::LoadGrades() {
  grades_ = materials::MaterialsInFamily(
      materials::MaterialFamilies().at(material_index_));
}

void Backend::Calculate() {
  const auto& material = grades_.at(grade_index_);
  result_.clear();
  result_["density"] = material.density.to<double>();
  if (material.melting_point) {
    result_["meltingPoint"] = material.melting_point->to<double>();
  }
  if (material.poissons_ratio) {
    result_["poissonsRatio"] = *material.poissons_ratio;
  }
  if (material.thermal_conductivity) {
    result_["thermalConductivity"] = *material.thermal_conductivity;
  }
  if (material.elastic_modulus) {
    result_["elasticModulus"] = material.elastic_modulus->to<double>();
  }
  result_["source"] = ToQString(material.source);

  try {
    std::vector<units::length::meter_t> dimensions(dimensions_.begin(),
                                                   dimensions_.end());
    const auto shape =
        shapes::CreateShape(shapes::ShapeTypes().at(shape_index_), dimensions);
    const core::interface::Object object(*shape, material);
    result_["mass"] = object.GetMass().to<double>();
    result_["massPerLength"] = object.GetMassPerLength()->to<double>();
    result_["volume"] = shape->GetVolume().to<double>();
    result_["surfaceArea"] = shape->GetSurfaceArea().to<double>();
    result_["outline"] = ToVariant(shape->GetSection().outline);
    result_["length"] = shape->GetLength().to<double>();
  } catch (const std::exception& error) {
    result_["error"] = QString::fromUtf8(error.what());
  }
  emit resultChanged();
}
} // namespace hexametric::gui
