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
#include <cmath>           // for std::isfinite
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
} // namespace

Backend::Backend(QObject* parent) : QObject(parent) {
  currency_ = QSettings().value("currency", "EUR").toString();
  LoadDefaultDimensions();
  LoadGrades();
  UpdateShape();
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
  const bool stl = path.endsWith(".stl", Qt::CaseInsensitive);
  const auto index = stl ? StlIndex() : DxfIndex();
  file_ = path;
  if (index != shape_index_) {
    shape_index_ = index;
    LoadDefaultDimensions();
    emit shapeChanged();
  }
  LoadFile();
  emit fileChanged();
  UpdateShape();
}

void Backend::setFileUnit(double meters) {
  file_unit_ = meters;
  LoadFile();
  UpdateShape();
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
      model_ = std::make_shared<shapes::StlShape>(path, unit);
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
  UpdateShape();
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

const materials::Material& Backend::GetMaterial() const {
  return grades_.at(grade_index_);
}

QString Backend::GetPriceKey() const {
  const auto& material = GetMaterial();
  auto key = "prices/" + currency_ + "/" + ToQString(material.family);
  if (!material.fineness) {
    // A slash would start a new group in the settings
    key += "/" + ToQString(material.grade).replace('/', '-');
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
  return GetMaterial().fineness
             ? QSettings().value("price_unit_precious", "g").toString()
             : QSettings().value("price_unit", "kg").toString();
}

void Backend::SetPriceUnit(const QString& unit) {
  if (unit == GetPriceUnit()) {
    return;
  }
  QSettings().setValue(
      GetMaterial().fineness ? "price_unit_precious" : "price_unit", unit);
  emit priceChanged();
}

double Backend::GetPrice() const {
  return QSettings().value(GetPriceKey(), 0).toDouble() *
         ToKilograms(GetPriceUnit());
}

void Backend::setPrice(double price) {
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
  shape_error_ = file_error_;
  try {
    if (model_) {
      mesh_ = MakeMesh(*model_);
      shape_ = model_;
    } else if (shape_error_.isEmpty()) {
      const std::vector<units::length::meter_t> dimensions(dimensions_.begin(),
                                                           dimensions_.end());
      const std::shared_ptr<shapes::ExtrudedShape> shape =
          section_ ? std::make_unique<shapes::ExtrudedShape>(*section_,
                                                             dimensions.back())
                   : shapes::CreateShape(shapes::ShapeTypes().at(shape_index_),
                                         dimensions);
      mesh_ = MakeMesh(*shape);
      shape_ = shape;
    }
  } catch (const std::exception& error) {
    shape_error_ = QString::fromUtf8(error.what());
  }
  emit meshChanged();
  Calculate();
}

void Backend::Calculate() {
  const auto& material = GetMaterial();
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

  if (material.fineness) {
    result_["fineness"] = *material.fineness;
  }
  if (!shape_) {
    result_["error"] = shape_error_;
    emit resultChanged();
    return;
  }

  const core::interface::Object object(*shape_, material);
  const auto mass = object.GetMass().to<double>();
  result_["mass"] = mass;
  result_["volume"] = shape_->GetVolume().to<double>();
  result_["surfaceArea"] = shape_->GetSurfaceArea().to<double>();
  if (const auto mass_per_length = object.GetMassPerLength()) {
    result_["massPerLength"] = mass_per_length->to<double>();
  }
  // Only the pure metal has a value in precious metals
  const auto paid_mass = mass * material.fineness.value_or(1);
  if (material.fineness) {
    result_["pureMass"] = paid_mass;
  }
  if (const auto price = QSettings().value(GetPriceKey(), 0).toDouble();
      price > 0) {
    result_["cost"] = paid_mass * price;
  }
  // The 3D view turns STL models, so use the axes of the file for them
  result_["size"] =
      QVariantList{mesh_->size[0], mesh_->size[1], mesh_->size[2]};
  if (model_) {
    const auto& size = model_->GetSize();
    result_["size"] = QVariantList{size[0].to<double>(), size[1].to<double>(),
                                   size[2].to<double>()};
  }
  emit resultChanged();
}
} // namespace hexametric::gui
