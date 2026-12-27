/**
 * @file backend.cc
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Connects the QML user interface to hexametric-core.
 *
 * @copyright Copyright (c) 2023 Supersonic Bee LLC
 * @license This project is released under the MIT license, see LICENSE.
 */
#include "hexametric/hexametric-gui/backend.h" // for Backend

#include <QClipboard>      // for QClipboard
#include <QFileDialog>     // for QFileDialog
#include <QFileInfo>       // for QFileInfo
#include <QGuiApplication> // for QGuiApplication
#include <QSaveFile>       // for QSaveFile
#include <QSettings>       // for QSettings
#include <QStandardPaths>  // for QStandardPaths
#include <algorithm>       // for std::any_of
#include <cmath>           // for std::isfinite
#include <exception>       // for std::exception
#include <filesystem>      // for std::filesystem::path
#include <limits>          // for std::numeric_limits
#include <memory>          // for std::unique_ptr
#include <stdexcept>       // for std::invalid_argument
#include <string_view>     // for std::string_view
#include <utility>         // for std::move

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

// The custom density comes after the material families of core
int CustomIndex() {
  return static_cast<int>(materials::MaterialFamilies().size());
}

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

QVariantMap ToEntry(const materials::Material& material, int material_index,
                    int grade_index) {
  QStringList aliases;
  for (const auto& alias : material.aliases) {
    aliases.push_back(ToQString(alias));
  }
  return {{"family", ToQString(material.family)},
          {"grade", ToQString(material.grade)},
          {"aliases", aliases.join(", ")},
          {"density", material.density.to<double>()},
          {"materialIndex", material_index},
          {"gradeIndex", grade_index}};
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
  // One after the other, only the last file is wanted
  loader_.setMaxThreadCount(1);
  currency_ = QSettings().value("currency", "EUR").toString();
}

void Backend::reset() {
  shape_index_ = -1;
  material_index_ = -1;
  grade_index_ = -1;
  grades_.clear();
  file_path_.clear();
  file_unit_ = 1e-3;
  density_ = std::numeric_limits<double>::quiet_NaN();
  custom_material_.reset();
  print_infill_ = std::numeric_limits<double>::quiet_NaN();
  print_shell_ = core::interface::PrintSettings{}.shell.to<double>();
  ClearDimensions();
  LoadFile();
  emit shapeChanged();
  emit fileChanged();
  emit materialChanged();
  emit gradeChanged();
  emit priceChanged();
  emit printChanged();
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
  file_path_.clear();
  LoadFile();
  emit shapeChanged();
  emit fileChanged();
  UpdateShape();
}

bool Backend::NeedsFile() const {
  return shape_index_ == StlIndex() || shape_index_ == DxfIndex();
}

QString Backend::GetFileName() const {
  return QFileInfo(file_path_).fileName();
}

void Backend::chooseFile() {
  const auto path = QFileDialog::getOpenFileName(
      nullptr, "Choose a 3D model or a drawing",
      QSettings().value("folder").toString(),
      "3D models and drawings (*.stl *.STL *.dxf *.DXF)");
  if (!path.isEmpty()) {
    QSettings().setValue("folder", QFileInfo(path).path());
    openFile(QUrl::fromLocalFile(path));
  }
}

void Backend::openFile(const QUrl& url) {
  const auto path = url.toLocalFile();
  if (path.isEmpty()) {
    return;
  }
  SelectFile(path);
  UseFile({});
  loading_ = true;
  emit fileChanged();
  UpdateShape();
  loader_.start([this, path, id = load_id_, stl = shape_index_ == StlIndex(),
                 unit = file_unit_] {
    auto file = std::make_shared<LoadedFile>(ReadGeometryFile(path, stl, unit));
    QMetaObject::invokeMethod(
        this,
        [this, id, file] {
          if (id == load_id_) {
            UseFile(std::move(*file));
            emit fileChanged();
            UpdateShape();
          }
        },
        Qt::QueuedConnection);
  });
}

void Backend::SetFile(const QString& path) {
  SelectFile(path);
  LoadFile();
  emit fileChanged();
  UpdateShape();
}

void Backend::SelectFile(const QString& path) {
  auto index = NeedsFile() ? shape_index_ : DxfIndex();
  if (path.endsWith(".stl", Qt::CaseInsensitive)) {
    index = StlIndex();
  } else if (path.endsWith(".dxf", Qt::CaseInsensitive)) {
    index = DxfIndex();
  }
  file_path_ = path;
  if (index != shape_index_) {
    shape_index_ = index;
    ClearDimensions();
    emit shapeChanged();
  }
}

void Backend::setFileUnit(double meters) {
  file_unit_ = meters;
  LoadFile();
  emit fileChanged();
  UpdateShape();
}

void Backend::LoadFile() {
  UseFile(
      NeedsFile() && !file_path_.isEmpty()
          ? ReadGeometryFile(file_path_, shape_index_ == StlIndex(), file_unit_)
          : LoadedFile{});
}

void Backend::UseFile(LoadedFile file) {
  ++load_id_;
  loading_ = false;
  file_ = std::move(file);
}

Backend::LoadedFile Backend::ReadGeometryFile(const QString& path, bool stl,
                                              double unit) {
  LoadedFile file;
  if (!path.endsWith(stl ? ".stl" : ".dxf", Qt::CaseInsensitive)) {
    file.error = "Only STL and DXF files are supported.";
    return file;
  }
  try {
    const std::filesystem::path std_path(path.toStdU16String());
    const units::length::meter_t meters{unit};
    file.info["bytes"] = QFileInfo(path).size();
    if (stl) {
      file.model = std::make_shared<shapes::StlShape>(std_path, meters);
      file.model_mesh = MakeMesh(*file.model);
      file.info["format"] = "STL";
      file.info["triangles"] =
          static_cast<int>(file.model->GetCorners().size() / 3);
    } else {
      file.section = shapes::ReadDxfSection(std_path, meters);
      if (const auto stored = shapes::ReadDxfUnit(std_path)) {
        file.stored_unit = stored->to<double>();
      }
      file.info["format"] = "DXF";
      file.info["outlines"] = static_cast<int>(file.section->outline.size());
    }
  } catch (const std::exception& error) {
    file = {};
    file.error = QString::fromUtf8(error.what());
    if (!file.error.endsWith('.')) {
      file.error += '.';
    }
  }
  return file;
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
  if (loading_) {
    return "loading";
  }
  if (shape_) {
    return "ready";
  }
  const bool invalid = !file_.error.isEmpty() || !dimension_error_.isEmpty() ||
                       std::any_of(dimensions_.begin(), dimensions_.end(),
                                   [](double meters) { return meters <= 0; });
  return invalid ? "invalid" : "incomplete";
}

QString Backend::GetGeometryMessage() const {
  if (shape_index_ < 0) {
    return "Select a shape, or an STL or DXF file, to get started.";
  }
  if (shape_) {
    return "";
  }
  if (loading_) {
    return "Loading " + GetFileName() + "…";
  }
  if (!file_.error.isEmpty()) {
    return file_.error;
  }
  if (NeedsFile() && file_path_.isEmpty()) {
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
  if (file_.model) {
    // The 3D view turns STL models, so use the axes of the file for them
    const auto& size = file_.model->GetSize();
    return {size[0].to<double>(), size[1].to<double>(), size[2].to<double>()};
  }
  return {mesh_->size[0], mesh_->size[1], mesh_->size[2]};
}

QStringList Backend::GetMaterials() const {
  QStringList names;
  for (const auto& family : materials::MaterialFamilies()) {
    names.push_back(ToQString(family));
  }
  names << "Custom density";
  return names;
}

void Backend::SetMaterialIndex(int index) {
  if (index == material_index_ || index < 0 || index > CustomIndex()) {
    return;
  }
  material_index_ = index;
  grade_index_ = -1;
  grades_.clear();
  if (!IsCustomMaterial()) {
    grades_ = materials::MaterialsInFamily(
        materials::MaterialFamilies().at(material_index_));
  }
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

QVariantList Backend::listMaterials(int material_index) const {
  QVariantList list;
  const auto families = materials::MaterialFamilies();
  for (int family = 0; family < static_cast<int>(families.size()); ++family) {
    if (material_index >= 0 && material_index != family) {
      continue;
    }
    int grade = 0;
    for (const auto& material :
         materials::MaterialsInFamily(families[family])) {
      list.push_back(ToEntry(material, family, grade++));
    }
  }
  return list;
}

QVariantList Backend::searchMaterials(const QString& text) const {
  QVariantList list;
  const auto families = GetMaterials();
  for (const auto* material : materials::SearchMaterials(text.toStdString())) {
    const auto grades = materials::MaterialsInFamily(material->family);
    const auto grade = std::find_if(grades.begin(), grades.end(),
                                    [material](const auto& other) {
                                      return other.grade == material->grade;
                                    });
    list.push_back(ToEntry(*material,
                           families.indexOf(ToQString(material->family)),
                           static_cast<int>(grade - grades.begin())));
  }
  return list;
}

bool Backend::IsCustomMaterial() const {
  return material_index_ == CustomIndex();
}

void Backend::setDensity(double density) {
  density_ = density;
  custom_material_.reset();
  if (std::isfinite(density) && density > 0) {
    custom_material_ = materials::CustomMaterial(
        units::density::kilograms_per_cubic_meter_t{density});
  }
  emit gradeChanged();
  emit priceChanged();
  Calculate();
}

bool Backend::IsPrintable() const {
  const auto* material = GetMaterial();
  return material != nullptr && materials::IsPrintable(*material);
}

void Backend::setPrintInfill(double infill) {
  print_infill_ = infill >= 0 && infill <= 1
                      ? infill
                      : std::numeric_limits<double>::quiet_NaN();
  Calculate();
}

void Backend::setPrintShell(double meters) {
  print_shell_ = meters;
  Calculate();
}

void Backend::copyToClipboard(const QString& text) const {
  QGuiApplication::clipboard()->setText(text);
}

QVariantMap Backend::exportResults(const QString& text,
                                   const QString& csv) const {
  // In a snap, the documents are in a folder that nobody looks into
  const auto documents = qEnvironmentVariable(
      "SNAP_REAL_HOME",
      QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation));
  const auto folder = QSettings().value("folder", documents).toString();
  const auto name = QFileInfo(file_path_).completeBaseName();
  const QString csv_filter = "CSV table (*.csv)";
  QString filter;
  auto path = QFileDialog::getSaveFileName(
      nullptr, "Export the results",
      folder + "/" + (name.isEmpty() ? "results" : name + " results") + ".txt",
      "Text (*.txt);;" + csv_filter, &filter);
  if (path.isEmpty()) {
    return {};
  }
  // Some file dialogs keep the suffix of the other type
  const bool use_csv =
      filter == csv_filter || path.endsWith(".csv", Qt::CaseInsensitive);
  if (use_csv && !path.endsWith(".csv", Qt::CaseInsensitive)) {
    if (path.endsWith(".txt", Qt::CaseInsensitive)) {
      path.chop(4);
    }
    path += ".csv";
    // The dialog only asked about the other name
    if (QFileInfo::exists(path)) {
      return {{"error", true},
              {"message", QFileInfo(path).fileName() + " already exists"}};
    }
  }
  QSaveFile file(path);
  // Spreadsheets need the byte order mark to read units such as cm³
  if (!file.open(QIODevice::WriteOnly) ||
      file.write(use_csv ? "\xEF\xBB\xBF" + csv.toUtf8() : text.toUtf8()) < 0 ||
      !file.commit()) {
    return {{"error", true},
            {"message", "Can't save the results: " + file.errorString()}};
  }
  return {{"error", false}, {"message", "Saved " + QFileInfo(path).fileName()}};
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
  if (IsCustomMaterial()) {
    return custom_material_ ? &*custom_material_ : nullptr;
  }
  return grade_index_ < 0 ? nullptr : &grades_.at(grade_index_);
}

QStringList Backend::GetPriceKeys() const {
  const auto* material = GetMaterial();
  if (material == nullptr) {
    return {};
  }
  const auto group = "prices/" + currency_ + "/";
  const auto family = ToQString(material->family);
  if (material->fineness || IsCustomMaterial()) {
    return {group + family};
  }
  // A slash in the grade would start a new group in the settings
  QStringList keys{group + family + "/" +
                   ToQString(material->grade).replace('/', '-')};
  // Aliases are the names that a grade had before
  for (const auto& alias : material->aliases) {
    const auto name = ToQString(alias);
    keys << group + (name.contains('/') ? name : family + "/" + name);
  }
  return keys;
}

double Backend::GetStoredPrice() const {
  const QSettings settings;
  for (const auto& key : GetPriceKeys()) {
    if (const auto price = settings.value(key, 0).toDouble(); price > 0) {
      return price;
    }
  }
  return 0;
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
  return GetStoredPrice() * ToKilograms(GetPriceUnit());
}

void Backend::setPrice(double price) {
  if (GetMaterial() == nullptr) {
    return;
  }
  const auto keys = GetPriceKeys();
  for (const auto& key : keys) {
    QSettings().remove(key);
  }
  if (std::isfinite(price) && price > 0) {
    QSettings().setValue(keys.first(), price / ToKilograms(GetPriceUnit()));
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
  if (file_.model) {
    mesh_ = file_.model_mesh;
    shape_ = file_.model;
  } else if (shape_index_ >= 0 && has_dimensions &&
             (!NeedsFile() || file_.section)) {
    try {
      const std::vector<units::length::meter_t> dimensions(dimensions_.begin(),
                                                           dimensions_.end());
      const std::shared_ptr<shapes::ExtrudedShape> shape =
          file_.section
              ? std::make_unique<shapes::ExtrudedShape>(*file_.section,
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
  if (material->glass_transition) {
    properties["glassTransition"] = material->glass_transition->to<double>();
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
  if (GetMaterial() != nullptr) {
    return "";
  }
  return IsCustomMaterial() ? "Enter the density." : "Select a grade.";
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
    auto used_mass = mass;
    if (IsPrintable() && !std::isnan(print_infill_) && print_shell_ > 0) {
      used_mass = object
                      .GetPrintedMass(
                          {print_infill_, units::length::meter_t{print_shell_}})
                      .to<double>();
      result_["printedMass"] = used_mass;
    }
    // Only the pure metal has a value in precious metals
    const auto paid_mass = used_mass * material->fineness.value_or(1);
    if (material->fineness) {
      result_["pureMass"] = paid_mass;
    }
    if (const auto price = GetStoredPrice(); price > 0) {
      result_["cost"] = paid_mass * price;
    }
  }
  emit resultChanged();
}
} // namespace hexametric::gui
