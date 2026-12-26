/**
 * @file backend.h
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Connects the QML user interface to hexametric-core.
 *
 * @copyright Copyright (c) 2023, HexaMetric, Org., All rights reserved.
 * @license This project is released under the MIT license, see LICENSE.
 */
#ifndef HEXAMETRIC_GUI_BACKEND_H_
#define HEXAMETRIC_GUI_BACKEND_H_
#include <hexametric/hexametric-core/interface/object_interface.h> // for Object
#include <hexametric/hexametric-core/materials/material.h> // for Material

#include <QObject>      // for QObject
#include <QString>      // for QString
#include <QStringList>  // for QStringList
#include <QVariantList> // for QVariantList
#include <QVariantMap>  // for QVariantMap
#include <memory>       // for std::unique_ptr
#include <optional>     // for std::optional
#include <vector>       // for std::vector

#include "hexametric/hexametric-gui/mesh.h" // for MeshPointer

namespace hexametric::gui {
/**
 * @brief Holds the selected shape, dimensions and material, and calculates the
 * part properties with hexametric-core whenever one of them changes.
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
  Q_PROPERTY(QStringList materials READ GetMaterials CONSTANT)
  Q_PROPERTY(int materialIndex READ GetMaterialIndex WRITE SetMaterialIndex
                 NOTIFY materialChanged)
  Q_PROPERTY(QStringList grades READ GetGrades NOTIFY materialChanged)
  Q_PROPERTY(
      int gradeIndex READ GetGradeIndex WRITE SetGradeIndex NOTIFY gradeChanged)
  Q_PROPERTY(
      QString currency READ GetCurrency WRITE SetCurrency NOTIFY priceChanged)
  Q_PROPERTY(QString priceUnit READ GetPriceUnit WRITE SetPriceUnit NOTIFY
                 priceChanged)
  Q_PROPERTY(double price READ GetPrice NOTIFY priceChanged)
  Q_PROPERTY(QVariantMap result READ GetResult NOTIFY resultChanged)
  Q_PROPERTY(hexametric::gui::MeshPointer mesh READ GetMesh NOTIFY meshChanged)

 public:
  explicit Backend(QObject* parent = nullptr);

  [[nodiscard]] QStringList GetShapes() const;
  [[nodiscard]] int GetShapeIndex() const { return shape_index_; }
  void SetShapeIndex(int index);

  /**
   * @brief True if the shape comes from an STL or DXF file
   */
  [[nodiscard]] bool NeedsFile() const;

  /**
   * @brief Name of the selected file without its folder, or empty
   */
  [[nodiscard]] QString GetFileName() const;

  /**
   * @brief Let the user choose an STL or DXF file
   */
  Q_INVOKABLE void chooseFile();

  /**
   * @brief Use a file, this also selects the matching shape
   */
  void SetFile(const QString& path);

  /**
   * @brief Set the unit of files that don't store it, in meters
   */
  Q_INVOKABLE void setFileUnit(double meters);

  /**
   * @brief Name and value of each dimension of the selected shape
   */
  [[nodiscard]] QVariantList GetDimensions() const;

  /**
   * @brief Set a dimension in meters. NaN marks an invalid input.
   */
  Q_INVOKABLE void setDimension(int index, double meters);

  [[nodiscard]] QStringList GetMaterials() const;
  [[nodiscard]] int GetMaterialIndex() const { return material_index_; }

  /**
   * @brief Select a material family, this also selects its first grade
   */
  void SetMaterialIndex(int index);

  [[nodiscard]] QStringList GetGrades() const;
  [[nodiscard]] int GetGradeIndex() const { return grade_index_; }
  void SetGradeIndex(int index);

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
   * @brief The part for the 3D view, or empty if it isn't valid
   */
  [[nodiscard]] const MeshPointer& GetMesh() const { return mesh_; }

  /**
   * @brief Properties of the current part. Unknown values are left out.
   *
   * If the dimensions don't make a valid shape, `error` tells why.
   */
  [[nodiscard]] QVariantMap GetResult() const { return result_; }

  /**
   * @brief Put text on the system clipboard
   */
  Q_INVOKABLE void copyToClipboard(const QString& text) const;

 signals:
  void shapeChanged();
  void fileChanged();
  void materialChanged();
  void gradeChanged();
  void priceChanged();
  void meshChanged();
  void resultChanged();

 private:
  void LoadDefaultDimensions();
  void LoadFile();
  void LoadGrades();
  void UpdateShape();
  [[nodiscard]] const core::materials::Material& GetMaterial() const;
  [[nodiscard]] QString GetPriceKey() const;
  void Calculate();

  int shape_index_{0};
  int material_index_{0};
  int grade_index_{0};
  std::vector<double> dimensions_;
  QString file_;
  double file_unit_{1e-3};
  QString file_error_;
  std::shared_ptr<const core::shapes::StlShape> model_;
  std::optional<core::shapes::Section> section_;
  std::shared_ptr<const core::shapes::Shape> shape_;
  QString shape_error_;
  MeshPointer mesh_;
  QString currency_;
  std::vector<core::materials::Material> grades_;
  QVariantMap result_;
};
} // namespace hexametric::gui
#endif // HEXAMETRIC_GUI_BACKEND_H_
