/**
 * @file backend.h
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Connects the QML user interface to hexametric-core.
 *
 * @copyright Copyright (c) 2023 Supersonic Bee LLC
 * @license This project is released under the MIT license, see LICENSE.
 */
#ifndef HEXAMETRIC_GUI_BACKEND_H_
#define HEXAMETRIC_GUI_BACKEND_H_
#include <hexametric/hexametric-core/interface/object_interface.h> // for Object
#include <hexametric/hexametric-core/materials/material.h> // for Material

#include <QObject>      // for QObject
#include <QString>      // for QString
#include <QStringList>  // for QStringList
#include <QThreadPool>  // for QThreadPool
#include <QUrl>         // for QUrl
#include <QVariant>     // for QVariant
#include <QVariantList> // for QVariantList
#include <QVariantMap>  // for QVariantMap
#include <limits>       // for std::numeric_limits
#include <memory>       // for std::unique_ptr
#include <optional>     // for std::optional
#include <vector>       // for std::vector

#include "hexametric/hexametric-gui/mesh.h" // for MeshPointer

namespace hexametric::gui {
/**
 * @brief Holds the configuration of one part and calculates its properties with
 * hexametric-core whenever something changes.
 *
 * Nothing is selected at first. An index of -1 means that there is no
 * selection, and a dimension of NaN that it isn't entered yet. There is only a
 * result if the geometry and the material are complete and valid.
 *
 * All values are in SI units. Unit conversion and formatting is done in QML.
 */
class Backend : public QObject {
  Q_OBJECT
  Q_PROPERTY(QStringList shapes READ GetShapes CONSTANT)
  Q_PROPERTY(
      int shapeIndex READ GetShapeIndex WRITE SetShapeIndex NOTIFY shapeChanged)
  Q_PROPERTY(QVariantList dimensions READ GetDimensions NOTIFY shapeChanged)
  Q_PROPERTY(bool needsFile READ NeedsFile NOTIFY shapeChanged)
  Q_PROPERTY(QString fileName READ GetFileName NOTIFY fileChanged)
  Q_PROPERTY(QString filePath READ GetFilePath NOTIFY fileChanged)
  Q_PROPERTY(QString fileError READ GetFileError NOTIFY fileChanged)
  Q_PROPERTY(double fileUnit READ GetFileUnit NOTIFY fileChanged)
  Q_PROPERTY(bool fileHasUnit READ FileHasUnit NOTIFY fileChanged)
  Q_PROPERTY(QVariantMap fileInfo READ GetFileInfo NOTIFY fileChanged)
  Q_PROPERTY(QString geometryState READ GetGeometryState NOTIFY geometryChanged)
  Q_PROPERTY(
      QString geometryMessage READ GetGeometryMessage NOTIFY geometryChanged)
  Q_PROPERTY(
      QString dimensionError READ GetDimensionError NOTIFY geometryChanged)
  Q_PROPERTY(QVariantList size READ GetSize NOTIFY geometryChanged)
  Q_PROPERTY(
      hexametric::gui::MeshPointer mesh READ GetMesh NOTIFY geometryChanged)
  Q_PROPERTY(QStringList materials READ GetMaterials CONSTANT)
  Q_PROPERTY(int materialIndex READ GetMaterialIndex WRITE SetMaterialIndex
                 NOTIFY materialChanged)
  Q_PROPERTY(QStringList grades READ GetGrades NOTIFY materialChanged)
  Q_PROPERTY(
      int gradeIndex READ GetGradeIndex WRITE SetGradeIndex NOTIFY gradeChanged)
  Q_PROPERTY(bool customMaterial READ IsCustomMaterial NOTIFY materialChanged)
  Q_PROPERTY(double density READ GetDensity NOTIFY gradeChanged)
  Q_PROPERTY(bool printable READ IsPrintable NOTIFY gradeChanged)
  Q_PROPERTY(double printInfill READ GetPrintInfill NOTIFY printChanged)
  Q_PROPERTY(double printShell READ GetPrintShell NOTIFY printChanged)
  Q_PROPERTY(
      QString currency READ GetCurrency WRITE SetCurrency NOTIFY priceChanged)
  Q_PROPERTY(QString priceUnit READ GetPriceUnit WRITE SetPriceUnit NOTIFY
                 priceChanged)
  Q_PROPERTY(double price READ GetPrice NOTIFY priceChanged)
  Q_PROPERTY(
      QVariantMap material READ GetMaterialProperties NOTIFY gradeChanged)
  Q_PROPERTY(QVariantMap result READ GetResult NOTIFY resultChanged)
  Q_PROPERTY(QString nextStep READ GetNextStep NOTIFY resultChanged)
  Q_PROPERTY(bool empty READ IsEmpty NOTIFY resultChanged)

 public:
  explicit Backend(QObject* parent = nullptr);

  /**
   * @brief True if nothing is selected
   */
  [[nodiscard]] bool IsEmpty() const {
    return shape_index_ < 0 && material_index_ < 0;
  }

  /**
   * @brief Go back to the empty state. Prices and units are kept.
   */
  Q_INVOKABLE void reset();

  [[nodiscard]] QStringList GetShapes() const;
  [[nodiscard]] int GetShapeIndex() const { return shape_index_; }

  /**
   * @brief Select a shape, this removes the dimensions and the file
   */
  void SetShapeIndex(int index);

  /**
   * @brief True if the shape comes from an STL or DXF file
   */
  [[nodiscard]] bool NeedsFile() const;

  /**
   * @brief Name of the selected file without its folder, or empty
   */
  [[nodiscard]] QString GetFileName() const;
  [[nodiscard]] const QString& GetFilePath() const { return file_path_; }

  /**
   * @brief Why the file can't be used, or empty
   */
  [[nodiscard]] const QString& GetFileError() const { return file_.error; }

  /**
   * @brief Unit of the coordinates in the file, in meters
   */
  [[nodiscard]] double GetFileUnit() const {
    return file_.stored_unit.value_or(file_unit_);
  }

  /**
   * @brief True if the file stores its unit, so that it can't be chosen
   */
  [[nodiscard]] bool FileHasUnit() const {
    return file_.stored_unit.has_value();
  }

  /**
   * @brief Facts about the loaded file, or empty
   *
   * "format", "bytes" and the number of "triangles" or "outlines"
   */
  [[nodiscard]] const QVariantMap& GetFileInfo() const { return file_.info; }

  /**
   * @brief Let the user choose an STL or DXF file
   */
  Q_INVOKABLE void chooseFile();

  /**
   * @brief Like SetFile, but reads the file in the background. The geometry
   * state is "loading" until then.
   */
  Q_INVOKABLE void openFile(const QUrl& url);

  /**
   * @brief Use a file, this also selects the matching shape
   */
  void SetFile(const QString& path);

  /**
   * @brief Set the unit of files that don't store it, in meters
   */
  Q_INVOKABLE void setFileUnit(double meters);

  /**
   * @brief Name, value and a common value (as an example) of each dimension of
   * the selected shape, in meters
   */
  [[nodiscard]] QVariantList GetDimensions() const;

  /**
   * @brief Set a dimension in meters
   *
   * @param meters NaN if it is missing, 0 if the input isn't valid
   */
  Q_INVOKABLE void setDimension(int index, double meters);

  /**
   * @brief State of the geometry, which doesn't depend on the material
   *
   * "empty" without a shape, "loading" while a file is read, "incomplete" if a
   * file or dimensions are missing, "invalid" if they can't be used, or "ready"
   */
  [[nodiscard]] QString GetGeometryState() const;

  /**
   * @brief What the user has to do to complete the geometry, or empty
   */
  [[nodiscard]] QString GetGeometryMessage() const;

  /**
   * @brief Why valid dimensions don't fit together, or empty
   */
  [[nodiscard]] const QString& GetDimensionError() const {
    return dimension_error_;
  }

  /**
   * @brief Size along x, y and z in meters, or empty
   */
  [[nodiscard]] QVariantList GetSize() const;

  /**
   * @brief The part for the 3D view, or empty if it isn't valid
   */
  [[nodiscard]] const MeshPointer& GetMesh() const { return mesh_; }

  /**
   * @brief The material families, followed by one for a custom density
   */
  [[nodiscard]] QStringList GetMaterials() const;
  [[nodiscard]] int GetMaterialIndex() const { return material_index_; }

  /**
   * @brief Select a material family, this removes the grade
   */
  void SetMaterialIndex(int index);

  [[nodiscard]] QStringList GetGrades() const;
  [[nodiscard]] int GetGradeIndex() const { return grade_index_; }
  void SetGradeIndex(int index);

  /**
   * @brief All grades of a family, or of all families if the index is -1
   *
   * Each one has a "family", a "grade", "aliases", a "density" in kg/m^3, a
   * "materialIndex" and a "gradeIndex".
   */
  Q_INVOKABLE QVariantList listMaterials(int material_index) const;

  /**
   * @brief Find grades in all families, the best matches come first
   *
   * The entries are the same as in listMaterials().
   */
  Q_INVOKABLE QVariantList searchMaterials(const QString& text) const;

  /**
   * @brief True if the user enters the density instead of a grade
   */
  [[nodiscard]] bool IsCustomMaterial() const;

  /**
   * @brief The entered density in kg/m^3, or NaN
   */
  [[nodiscard]] double GetDensity() const { return density_; }
  Q_INVOKABLE void setDensity(double density);

  /**
   * @brief True if the selected material is a plastic that can be 3D printed
   */
  [[nodiscard]] bool IsPrintable() const;

  /**
   * @brief Infill of a 3D printed part from 0 to 1, or NaN for a solid part
   */
  [[nodiscard]] double GetPrintInfill() const { return print_infill_; }
  Q_INVOKABLE void setPrintInfill(double infill);

  /**
   * @brief Thickness of the walls of a 3D printed part in meters
   */
  [[nodiscard]] double GetPrintShell() const { return print_shell_; }
  Q_INVOKABLE void setPrintShell(double meters);

  /**
   * @brief Prices are stored for each currency, there is no conversion
   */
  [[nodiscard]] const QString& GetCurrency() const { return currency_; }
  void SetCurrency(const QString& currency);

  /**
   * @brief Unit of the price: "g", "ozt" (troy ounce) or "kg"
   */
  [[nodiscard]] QString GetPriceUnit() const;
  void SetPriceUnit(const QString& unit);

  /**
   * @brief Price of the material for one price unit, or 0 if it isn't known
   *
   * Precious metals have one price for the pure metal, which all grades share.
   */
  [[nodiscard]] double GetPrice() const;

  /**
   * @brief Store the price of the material, 0 removes it
   */
  Q_INVOKABLE void setPrice(double price);

  /**
   * @brief Properties of the selected grade. Unknown values are left out.
   */
  [[nodiscard]] QVariantMap GetMaterialProperties() const;

  /**
   * @brief Calculated values, or empty if something is missing or invalid
   */
  [[nodiscard]] const QVariantMap& GetResult() const { return result_; }

  /**
   * @brief What the user has to do to get a result, or empty
   */
  [[nodiscard]] QString GetNextStep() const;

  /**
   * @brief Settings of the user interface that are kept between sessions
   */
  Q_INVOKABLE QVariant uiSetting(const QString& name,
                                 const QVariant& fallback) const;
  Q_INVOKABLE void setUiSetting(const QString& name, const QVariant& value);

  /**
   * @brief Put text on the system clipboard
   */
  Q_INVOKABLE void copyToClipboard(const QString& text) const;

  /**
   * @brief Let the user save the results as a text or CSV file
   *
   * @return A "message" for the user and if there was an "error", or empty if
   * the user canceled
   */
  Q_INVOKABLE QVariantMap exportResults(const QString& text,
                                        const QString& csv) const;

 signals:
  void shapeChanged();
  void fileChanged();
  void materialChanged();
  void gradeChanged();
  void priceChanged();
  void printChanged();
  void geometryChanged();
  void resultChanged();
  void wasReset();

 private:
  /**
   * @brief Everything that comes from an STL or DXF file
   */
  struct LoadedFile {
    std::shared_ptr<const core::shapes::StlShape> model;
    MeshPointer model_mesh;
    std::optional<core::shapes::Section> section;
    std::optional<double> stored_unit;
    QVariantMap info;
    QString error;
  };

  /**
   * @brief Read a file. This doesn't use the backend, so any thread can do it.
   */
  static LoadedFile ReadGeometryFile(const QString& path, bool stl,
                                     double unit);

  void ClearDimensions();

  /**
   * @brief Remember the path and select the shape for it, without reading it
   */
  void SelectFile(const QString& path);
  void LoadFile();
  void UseFile(LoadedFile file);
  void UpdateShape();
  void Calculate();

  /**
   * @brief The selected grade, or nullptr
   */
  [[nodiscard]] const core::materials::Material* GetMaterial() const;

  /**
   * @brief Where the price of the material is stored, followed by the places
   * that older versions used
   */
  [[nodiscard]] QStringList GetPriceKeys() const;

  /**
   * @brief Price of the material for one kg, or 0 if it isn't known
   */
  [[nodiscard]] double GetStoredPrice() const;

  int shape_index_{-1};
  int material_index_{-1};
  int grade_index_{-1};
  std::vector<double> dimensions_;
  QString file_path_;
  double file_unit_{1e-3};
  LoadedFile file_;
  bool loading_{false};
  // ! Tells the file that is wanted from the ones that were replaced meanwhile.
  int load_id_{0};
  std::shared_ptr<const core::shapes::Shape> shape_;
  QString dimension_error_;
  MeshPointer mesh_;
  QString currency_;
  std::vector<core::materials::Material> grades_;
  double density_{std::numeric_limits<double>::quiet_NaN()};
  std::optional<core::materials::Material> custom_material_;
  double print_infill_{std::numeric_limits<double>::quiet_NaN()};
  double print_shell_{core::interface::PrintSettings{}.shell.to<double>()};
  QVariantMap result_;
  // ! The last member, because it waits for its threads when it is destroyed.
  QThreadPool loader_;
};
} // namespace hexametric::gui
#endif // HEXAMETRIC_GUI_BACKEND_H_
