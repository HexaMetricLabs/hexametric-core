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
#include <hexametric/hexametric-core/materials/material.h> // for Material

#include <QObject>      // for QObject
#include <QString>      // for QString
#include <QStringList>  // for QStringList
#include <QVariantList> // for QVariantList
#include <QVariantMap>  // for QVariantMap
#include <vector>       // for std::vector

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
  Q_PROPERTY(QStringList materials READ GetMaterials CONSTANT)
  Q_PROPERTY(int materialIndex READ GetMaterialIndex WRITE SetMaterialIndex
                 NOTIFY materialChanged)
  Q_PROPERTY(QStringList grades READ GetGrades NOTIFY materialChanged)
  Q_PROPERTY(
      int gradeIndex READ GetGradeIndex WRITE SetGradeIndex NOTIFY gradeChanged)
  Q_PROPERTY(QVariantMap result READ GetResult NOTIFY resultChanged)

 public:
  explicit Backend(QObject* parent = nullptr);

  [[nodiscard]] QStringList GetShapes() const;
  [[nodiscard]] int GetShapeIndex() const { return shape_index_; }
  void SetShapeIndex(int index);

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
  void materialChanged();
  void gradeChanged();
  void resultChanged();

 private:
  void LoadDefaultDimensions();
  void LoadGrades();
  void Calculate();

  int shape_index_{0};
  int material_index_{0};
  int grade_index_{0};
  std::vector<double> dimensions_;
  std::vector<core::materials::Material> grades_;
  QVariantMap result_;
};
} // namespace hexametric::gui
#endif // HEXAMETRIC_GUI_BACKEND_H_
