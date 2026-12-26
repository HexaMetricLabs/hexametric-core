/**
 * @file backend.h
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
#ifndef HEXAMETRIC_GUI_EXECUTABLES_APPS_HEXAMETRIC_GUI_BACKEND_H_
#define HEXAMETRIC_GUI_EXECUTABLES_APPS_HEXAMETRIC_GUI_BACKEND_H_
#include <hexametric/hexametric-core/materials/alloy_coppers.h> // for AlloyCoppers
#include <hexametric/hexametric-core/materials/alloy_steels.h> // for AlloySteels
#include <hexametric/hexametric-core/materials/aluminium.h>    // for Aluminium
#include <hexametric/hexametric-core/materials/brass.h>        // for Brass

#include <QObject>     // for QObject
#include <QString>     // for QString
#include <QStringList> // for QStringList
#include <QVariantMap> // for QVariantMap
#include <memory>      // for std::unique_ptr
#include <variant>     // for std::variant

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
  Q_PROPERTY(QStringList materials READ GetMaterials CONSTANT)
  Q_PROPERTY(QStringList grades READ GetGrades NOTIFY materialChanged)
  Q_PROPERTY(int materialIndex READ GetMaterialIndex WRITE SetMaterialIndex
                 NOTIFY materialChanged)
  Q_PROPERTY(
      int gradeIndex READ GetGradeIndex WRITE SetGradeIndex NOTIFY gradeChanged)
  Q_PROPERTY(
      double radius READ GetRadius WRITE SetRadius NOTIFY dimensionsChanged)
  Q_PROPERTY(
      double length READ GetLength WRITE SetLength NOTIFY dimensionsChanged)
  Q_PROPERTY(QVariantMap result READ GetResult NOTIFY resultChanged)

 public:
  /**
   * @brief Construct a new Backend object with a default part
   *
   * @param parent
   */
  explicit Backend(QObject* parent = nullptr);

  /**
   * @brief Destroy the Backend object
   */
  ~Backend() override = default;

  Backend(const Backend&) = delete;
  Backend(Backend&&) = delete;
  Backend& operator=(const Backend&) = delete;
  Backend& operator=(Backend&&) = delete;

  /**
   * @brief Names of the shapes that hexametric-core can calculate
   */
  [[nodiscard]] QStringList GetShapes() const;

  /**
   * @brief Names of the material families
   */
  [[nodiscard]] QStringList GetMaterials() const;

  /**
   * @brief Names of the grades in the selected material family
   */
  [[nodiscard]] QStringList GetGrades() const;

  [[nodiscard]] int GetMaterialIndex() const { return material_index_; }
  [[nodiscard]] int GetGradeIndex() const { return grade_index_; }
  [[nodiscard]] double GetRadius() const { return radius_; }
  [[nodiscard]] double GetLength() const { return length_; }

  /**
   * @brief Calculated properties of the current part
   *
   * `dimensionsValid` tells if `volume` and `surfaceArea` are present.
   * `materialValid` tells if the material properties are present, it is false
   * for grades that only have placeholder values in hexametric-core.
   * `mass` is present if both are true.
   */
  [[nodiscard]] QVariantMap GetResult() const { return result_; }

  /**
   * @brief Select a material family, this also selects its first grade
   */
  void SetMaterialIndex(int index);

  void SetGradeIndex(int index);

  /**
   * @brief Set the radius in meters. NaN marks an invalid input.
   */
  void SetRadius(double radius);

  /**
   * @brief Set the length in meters. NaN marks an invalid input.
   */
  void SetLength(double length);

  /**
   * @brief Put text on the system clipboard
   */
  Q_INVOKABLE void copyToClipboard(const QString& text) const;

 signals:
  void materialChanged();
  void gradeChanged();
  void dimensionsChanged();
  void resultChanged();

 private:
  using Material =
      std::variant<std::unique_ptr<hexametric::core::materials::AlloyCoppers>,
                   std::unique_ptr<hexametric::core::materials::AlloySteels>,
                   std::unique_ptr<hexametric::core::materials::Aluminium>,
                   std::unique_ptr<hexametric::core::materials::Brass>>;

  /**
   * @brief Create the core material for the selected family and grade
   */
  void LoadMaterial();

  /**
   * @brief Recalculate the result
   */
  void Calculate();

  int material_index_{0};
  int grade_index_{0};
  double radius_{0.1};
  double length_{0.2};
  Material material_;
  QVariantMap result_;
};
} // namespace hexametric::gui
#endif // HEXAMETRIC_GUI_EXECUTABLES_APPS_HEXAMETRIC_GUI_BACKEND_H_
