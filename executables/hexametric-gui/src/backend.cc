/**
 * @file backend.cc
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Connects the QML user interface to hexametric-core.
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
 * @license This project is released under the MIT license, see LICENSE.
 */
#include "hexametric/hexametric-gui/backend.h" // for Backend

#include <QClipboard>      // for QClipboard
#include <QFileDialog>     // for QFileDialog
#include <QFileInfo>       // for QFileInfo
#include <QGuiApplication> // for QGuiApplication
#include <exception>       // for std::exception
#include <filesystem>      // for std::filesystem::path
#include <memory>          // for std::unique_ptr
#include <string_view>     // for std::string_view

namespace hexametric::gui {
namespace {
namespace materials = hexametric::core::materials;
namespace shapes = hexametric::core::shapes;

QString ToQString(std::string_view text) {
  return QString::fromUtf8(text.data(), static_cast<int>(text.size()));
}

// The shapes from files come after the shape types of core
int StlIndex() { return static_cast<int>(shapes::ShapeTypes().size()); }
int DxfIndex() { return StlIndex() + 1; }

/**
 * @brief The dimensions the user can enter for a shape
 */
std::vector<shapes::Dimension> GetShapeDimensions(int shape_index) {
  if (shape_index == StlIndex()) {
    return {};
  }
  if (shape_index == DxfIndex()) {
    return {{"Length", units::length::meter_t{0.1}}};
  }
  return shapes::ShapeTypes().at(shape_index).dimensions;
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
  names << "STL file" << "DXF file";
  return names;
}

void Backend::SetShapeIndex(int index) {
  if (index == shape_index_ || index < 0 || index > DxfIndex()) {
    return;
  }
  shape_index_ = index;
  LoadDefaultDimensions();
  file_.clear();
  LoadFile();
  emit shapeChanged();
  emit fileChanged();
  Calculate();
}

bool Backend::NeedsFile() const {
  return shape_index_ == StlIndex() || shape_index_ == DxfIndex();
}

QString Backend::GetFileName() const { return QFileInfo(file_).fileName(); }

void Backend::chooseFile() {
  const bool stl = shape_index_ == StlIndex();
  const auto path = QFileDialog::getOpenFileName(
      nullptr, stl ? "Choose a 3D model" : "Choose a drawing",
      QFileInfo(file_).path(),
      stl ? "STL files (*.stl *.STL)" : "DXF files (*.dxf *.DXF)");
  if (!path.isEmpty()) {
    SetFile(path);
  }
}

void Backend::SetFile(const QString& path) {
  file_ = path;
  LoadFile();
  emit fileChanged();
  Calculate();
}

void Backend::setFileUnit(double meters) {
  file_unit_ = meters;
  LoadFile();
  Calculate();
}

void Backend::LoadFile() {
  model_.reset();
  section_.reset();
  file_error_.clear();
  if (!NeedsFile()) {
    return;
  }
  if (file_.isEmpty()) {
    file_error_ = "Choose a file";
    return;
  }
  try {
    const std::filesystem::path path(file_.toStdU16String());
    const units::length::meter_t unit{file_unit_};
    if (shape_index_ == StlIndex()) {
      model_.emplace(path, unit);
    } else {
      section_ = shapes::ReadDxfSection(path, unit);
    }
  } catch (const std::exception& error) {
    file_error_ = QString::fromUtf8(error.what());
  }
}

QVariantList Backend::GetDimensions() const {
  QVariantList list;
  const auto dimensions = GetShapeDimensions(shape_index_);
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
  for (const auto& dimension : GetShapeDimensions(shape_index_)) {
    dimensions_.push_back(dimension.default_value.to<double>());
  }
}

void Backend::LoadGrades() {
  grades_ = materials::MaterialsInFamily(
      materials::MaterialFamilies().at(material_index_));
}

void Backend::AddProperties(const core::interface::Object& object,
                            const core::shapes::Shape& shape) {
  result_["mass"] = object.GetMass().to<double>();
  result_["volume"] = shape.GetVolume().to<double>();
  result_["surfaceArea"] = shape.GetSurfaceArea().to<double>();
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

  if (!file_error_.isEmpty()) {
    result_["error"] = file_error_;
    emit resultChanged();
    return;
  }
  try {
    if (model_) {
      QVariantList size;
      for (const auto& side : model_->GetSize()) {
        size.push_back(side.to<double>());
      }
      result_["size"] = size;
      AddProperties(core::interface::Object(*model_, material), *model_);
    } else {
      const std::vector<units::length::meter_t> dimensions(dimensions_.begin(),
                                                           dimensions_.end());
      const auto shape =
          section_ ? std::make_unique<shapes::ExtrudedShape>(*section_,
                                                             dimensions.back())
                   : shapes::CreateShape(shapes::ShapeTypes().at(shape_index_),
                                         dimensions);
      const core::interface::Object object(*shape, material);
      AddProperties(object, *shape);
      result_["massPerLength"] = object.GetMassPerLength()->to<double>();
      result_["outline"] = ToVariant(shape->GetSection().outline);
      result_["length"] = shape->GetLength().to<double>();
    }
  } catch (const std::exception& error) {
    result_["error"] = QString::fromUtf8(error.what());
  }
  emit resultChanged();
}
} // namespace hexametric::gui
