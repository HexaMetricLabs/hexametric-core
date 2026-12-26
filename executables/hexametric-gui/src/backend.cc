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
#include <QSettings>       // for QSettings
#include <algorithm>       // for std::any_of
#include <cmath>           // for std::isfinite
#include <exception>       // for std::exception
#include <filesystem>      // for std::filesystem::path
#include <limits>          // for std::numeric_limits
#include <memory>          // for std::unique_ptr
#include <stdexcept>       // for std::invalid_argument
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
  if (shape_index < 0 || shape_index == StlIndex()) {
    return {};
  }
  if (shape_index == DxfIndex()) {
    return {{"Thickness", units::length::meter_t{1e-3}}};
  }
  return shapes::ShapeTypes().at(shape_index).dimensions;
}

/**
 * @brief Mass of a price unit in kg
 */
double ToKilograms(const QString& unit) {
  return unit == "g" ? 1e-3 : unit == "ozt" ? 0.0311034768 : 1;
}

/**
 * @brief Join names to "a, b and c"
 */
QString Join(const QStringList& names) {
  if (names.size() < 2) {
    return names.join("");
  }
  return names.mid(0, names.size() - 1).join(", ") + " and " + names.last();
}
} // namespace

Backend::Backend(QObject* parent) : QObject(parent) {
  currency_ = QSettings().value("currency", "EUR").toString();
}

void Backend::reset() {
  shape_index_ = -1;
  material_index_ = -1;
  grade_index_ = -1;
  grades_.clear();
  file_.clear();
  file_unit_ = 1e-3;
  ClearDimensions();
  LoadFile();
  emit shapeChanged();
  emit fileChanged();
  emit materialChanged();
  emit gradeChanged();
  emit priceChanged();
  UpdateShape();
  emit wasReset();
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
  ClearDimensions();
  file_.clear();
  LoadFile();
  emit shapeChanged();
  emit fileChanged();
  UpdateShape();
}

bool Backend::NeedsFile() const {
  return shape_index_ == StlIndex() || shape_index_ == DxfIndex();
}

QString Backend::GetFileName() const { return QFileInfo(file_).fileName(); }

void Backend::chooseFile() {
  const auto path = QFileDialog::getOpenFileName(
      nullptr, "Choose a 3D model or a drawing",
      QSettings().value("folder").toString(),
      "3D models and drawings (*.stl *.STL *.dxf *.DXF)");
  if (!path.isEmpty()) {
    QSettings().setValue("folder", QFileInfo(path).path());
    SetFile(path);
  }
}

void Backend::SetFile(const QString& path) {
  auto index = NeedsFile() ? shape_index_ : DxfIndex();
  if (path.endsWith(".stl", Qt::CaseInsensitive)) {
    index = StlIndex();
  } else if (path.endsWith(".dxf", Qt::CaseInsensitive)) {
    index = DxfIndex();
  }
  file_ = path;
  if (index != shape_index_) {
    shape_index_ = index;
    ClearDimensions();
    emit shapeChanged();
  }
  LoadFile();
  emit fileChanged();
  UpdateShape();
}

void Backend::setFileUnit(double meters) {
  file_unit_ = meters;
  LoadFile();
  emit fileChanged();
  UpdateShape();
}

void Backend::LoadFile() {
  model_.reset();
  section_.reset();
  stored_file_unit_.reset();
  file_error_.clear();
  if (!NeedsFile() || file_.isEmpty()) {
    return;
  }
  const bool stl = shape_index_ == StlIndex();
  if (!file_.endsWith(stl ? ".stl" : ".dxf", Qt::CaseInsensitive)) {
    file_error_ = "Only STL and DXF files are supported.";
    return;
  }
  try {
    const std::filesystem::path path(file_.toStdU16String());
    const units::length::meter_t unit{file_unit_};
    if (stl) {
      model_ = std::make_shared<shapes::StlShape>(path, unit);
    } else {
      section_ = shapes::ReadDxfSection(path, unit);
      if (const auto stored = shapes::ReadDxfUnit(path)) {
        stored_file_unit_ = stored->to<double>();
      }
    }
  } catch (const std::exception& error) {
    file_error_ = QString::fromUtf8(error.what());
  }
}

QVariantList Backend::GetDimensions() const {
  QVariantList list;
  const auto dimensions = GetShapeDimensions(shape_index_);
  for (std::size_t i = 0; i < dimensions.size(); ++i) {
    list.push_back(
        QVariantMap{{"name", ToQString(dimensions[i].name)},
                    {"meters", dimensions_.at(i)},
                    {"example", dimensions[i].default_value.to<double>()}});
  }
  return list;
}

void Backend::setDimension(int index, double meters) {
  if (index < 0 || index >= static_cast<int>(dimensions_.size())) {
    return;
  }
  dimensions_[index] = meters;
  UpdateShape();
}

QString Backend::GetGeometryState() const {
  if (shape_index_ < 0) {
    return "empty";
  }
  if (shape_) {
    return "ready";
  }
  const bool invalid = !file_error_.isEmpty() || !dimension_error_.isEmpty() ||
                       std::any_of(dimensions_.begin(), dimensions_.end(),
                                   [](double meters) { return meters <= 0; });
  return invalid ? "invalid" : "incomplete";
}

QString Backend::GetGeometryMessage() const {
  if (shape_index_ < 0) {
    return "Select a shape or open a supported geometry file to get started.";
  }
  if (shape_) {
    return "";
  }
  if (!file_error_.isEmpty()) {
    return file_error_;
  }
  if (NeedsFile() && file_.isEmpty()) {
    return shape_index_ == StlIndex() ? "Choose an STL file."
                                      : "Choose a DXF file.";
  }
  if (!dimension_error_.isEmpty()) {
    return dimension_error_ + ".";
  }
  QStringList missing;
  const auto dimensions = GetShapeDimensions(shape_index_);
  for (std::size_t i = 0; i < dimensions.size(); ++i) {
    if (dimensions_[i] <= 0) {
      return "Correct the highlighted dimensions.";
    }
    if (std::isnan(dimensions_[i])) {
      missing.push_back(ToQString(dimensions[i].name).toLower());
    }
  }
  return "Enter the " + Join(missing) + ".";
}

QVariantList Backend::GetSize() const {
  if (!shape_) {
    return {};
  }
  if (model_) {
    // The 3D view turns STL models, so use the axes of the file for them
    const auto& size = model_->GetSize();
    return {size[0].to<double>(), size[1].to<double>(), size[2].to<double>()};
  }
  return {mesh_->size[0], mesh_->size[1], mesh_->size[2]};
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
  grade_index_ = -1;
  grades_ = materials::MaterialsInFamily(
      materials::MaterialFamilies().at(material_index_));
  emit materialChanged();
  emit gradeChanged();
  emit priceChanged();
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
  emit priceChanged();
  Calculate();
}

void Backend::copyToClipboard(const QString& text) const {
  QGuiApplication::clipboard()->setText(text);
}

QVariant Backend::uiSetting(const QString& name,
                            const QVariant& fallback) const {
  return QSettings().value("ui/" + name, fallback);
}

void Backend::setUiSetting(const QString& name, const QVariant& value) {
  QSettings().setValue("ui/" + name, value);
}

void Backend::ClearDimensions() {
  dimensions_.assign(GetShapeDimensions(shape_index_).size(),
                     std::numeric_limits<double>::quiet_NaN());
}

const materials::Material* Backend::GetMaterial() const {
  return grade_index_ < 0 ? nullptr : &grades_.at(grade_index_);
}

QString Backend::GetPriceKey() const {
  const auto* material = GetMaterial();
  if (material == nullptr) {
    return "";
  }
  auto key = "prices/" + currency_ + "/" + ToQString(material->family);
  if (!material->fineness) {
    // A slash would start a new group in the settings
    key += "/" + ToQString(material->grade).replace('/', '-');
  }
  return key;
}

void Backend::SetCurrency(const QString& currency) {
  if (currency == currency_) {
    return;
  }
  currency_ = currency;
  QSettings().setValue("currency", currency);
  emit priceChanged();
  Calculate();
}

QString Backend::GetPriceUnit() const {
  const auto* material = GetMaterial();
  return material != nullptr && material->fineness
             ? QSettings().value("price_unit_precious", "g").toString()
             : QSettings().value("price_unit", "kg").toString();
}

void Backend::SetPriceUnit(const QString& unit) {
  const auto* material = GetMaterial();
  if (material == nullptr || unit == GetPriceUnit()) {
    return;
  }
  QSettings().setValue(
      material->fineness ? "price_unit_precious" : "price_unit", unit);
  emit priceChanged();
}

double Backend::GetPrice() const {
  if (GetMaterial() == nullptr) {
    return 0;
  }
  return QSettings().value(GetPriceKey(), 0).toDouble() *
         ToKilograms(GetPriceUnit());
}

void Backend::setPrice(double price) {
  if (GetMaterial() == nullptr) {
    return;
  }
  if (std::isfinite(price) && price > 0) {
    QSettings().setValue(GetPriceKey(), price / ToKilograms(GetPriceUnit()));
  } else {
    QSettings().remove(GetPriceKey());
  }
  Calculate();
}

void Backend::UpdateShape() {
  shape_.reset();
  mesh_.reset();
  dimension_error_.clear();
  const bool has_dimensions =
      std::all_of(dimensions_.begin(), dimensions_.end(),
                  [](double meters) { return meters > 0; });
  if (model_) {
    mesh_ = MakeMesh(*model_);
    shape_ = model_;
  } else if (shape_index_ >= 0 && has_dimensions &&
             (!NeedsFile() || section_)) {
    try {
      const std::vector<units::length::meter_t> dimensions(dimensions_.begin(),
                                                           dimensions_.end());
      const std::shared_ptr<shapes::ExtrudedShape> shape =
          section_ ? std::make_unique<shapes::ExtrudedShape>(*section_,
                                                             dimensions.back())
                   : shapes::CreateShape(shapes::ShapeTypes().at(shape_index_),
                                         dimensions);
      if (!std::isnormal(shape->GetVolume().to<double>()) ||
          !std::isfinite(shape->GetSurfaceArea().to<double>())) {
        throw std::invalid_argument("The part is too large or too small");
      }
      mesh_ = MakeMesh(*shape);
      shape_ = shape;
    } catch (const std::exception& error) {
      dimension_error_ = QString::fromUtf8(error.what());
    }
  }
  emit geometryChanged();
  Calculate();
}

QVariantMap Backend::GetMaterialProperties() const {
  const auto* material = GetMaterial();
  if (material == nullptr) {
    return {};
  }
  QVariantMap properties{{"family", ToQString(material->family)},
                         {"grade", ToQString(material->grade)},
                         {"density", material->density.to<double>()},
                         {"source", ToQString(material->source)}};
  if (material->melting_point) {
    properties["meltingPoint"] = material->melting_point->to<double>();
  }
  if (material->poissons_ratio) {
    properties["poissonsRatio"] = *material->poissons_ratio;
  }
  if (material->thermal_conductivity) {
    properties["thermalConductivity"] = *material->thermal_conductivity;
  }
  if (material->elastic_modulus) {
    properties["elasticModulus"] = material->elastic_modulus->to<double>();
  }
  if (material->fineness) {
    properties["fineness"] = *material->fineness;
  }
  return properties;
}

QString Backend::GetNextStep() const {
  if (!shape_) {
    return GetGeometryMessage();
  }
  if (material_index_ < 0) {
    return "Select a material.";
  }
  return grade_index_ < 0 ? "Select a grade." : "";
}

void Backend::Calculate() {
  result_.clear();
  const auto* material = GetMaterial();
  if (shape_ && material != nullptr) {
    const core::interface::Object object(*shape_, *material);
    const auto mass = object.GetMass().to<double>();
    result_["mass"] = mass;
    result_["volume"] = shape_->GetVolume().to<double>();
    result_["surfaceArea"] = shape_->GetSurfaceArea().to<double>();
    if (const auto mass_per_length = object.GetMassPerLength()) {
      result_["massPerLength"] = mass_per_length->to<double>();
    }
    // Only the pure metal has a value in precious metals
    const auto paid_mass = mass * material->fineness.value_or(1);
    if (material->fineness) {
      result_["pureMass"] = paid_mass;
    }
    if (const auto price = QSettings().value(GetPriceKey(), 0).toDouble();
        price > 0) {
      result_["cost"] = paid_mass * price;
    }
  }
  emit resultChanged();
}
} // namespace hexametric::gui
