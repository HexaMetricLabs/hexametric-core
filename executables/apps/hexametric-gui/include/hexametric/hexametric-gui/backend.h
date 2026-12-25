/**
 * @file backend.h
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief @todo(jimmyhalimi): Add brief.
 * @version 0.1
 * @date 2023-05-20
 *
 * @copyright Copyright (c) 2023, MassCalculator, Org., All rights reserved.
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
#include <hexametric/hexametric-core/interface/object_interface.h> // for Object<T, U>
#include <hexametric/hexametric-core/materials/alloy_coppers.h> // for AlloyCoppers
#include <hexametric/hexametric-core/materials/material.h> // for Material<T>
#include <hexametric/hexametric-core/shapes/cylinder.h> // for Cylinder
#include <hexametric/hexametric-core/shapes/shape.h>    // for Shape<T>

#include <QObject>     // for QObject
#include <QQmlEngine>  // for QQmlEngine
#include <QStringList> // for QStringList
#include <memory>      // for std::unique_ptr

namespace hexametric::gui {
/**
 * @brief This class is responsible to creating all the variables needed for
 * HexaMetric functioning
 */
class Backend : public QObject {
  Q_OBJECT

 public:
  /**
   * @brief Construct a new Backend object
   *
   * @param parent
   */
  explicit Backend(QObject* parent = nullptr);

  /**
   * @brief Destroy the Backend object
   */
  ~Backend() override;

  /**
   * @brief Get the Materials object
   *
   * @return Q_INVOKABLE
   */
  Q_INVOKABLE QStringList getMaterials();

  /**
   * @brief Get the Material Types object
   *
   * @return Q_INVOKABLE
   */
  Q_INVOKABLE QStringList getMaterialTypes();

  /**
   * @brief Get the Shapes object
   *
   * @return Q_INVOKABLE
   */
  Q_INVOKABLE QStringList getShapes();

  /**
   * @brief Delete copy constructor
   */
  Backend(const Backend&) = delete;

  /**
   * @brief Delete move constructor
   */
  Backend(Backend&&) = delete;

  /**
   * @brief Delete assignment operator
   */
  Backend& operator=(const Backend&) = delete;

  /**
   * @brief Delete move assignment operator
   */
  Backend& operator=(Backend&&) = delete;

  /**
   * @brief @todo(jimmyhalimi): Add doxy documentation.
   *
   * @param qml_engine
   */
  void Initialize(QQmlEngine* qml_engine = nullptr);

 private:
  std::unique_ptr<hexametric::core::shapes::Shape<
      hexametric::core::shapes::Cylinder>>
      shape_;

  std::unique_ptr<hexametric::core::materials::Material<
      hexametric::core::materials::AlloyCoppers>>
      material_;

  std::unique_ptr<hexametric::core::interface::Object<
      hexametric::core::shapes::Shape<
          hexametric::core::shapes::Cylinder>,
      hexametric::core::materials::Material<
          hexametric::core::materials::AlloyCoppers>>>
      object_;
};
} // namespace hexametric::gui
#endif // HEXAMETRIC_GUI_EXECUTABLES_APPS_HEXAMETRIC_GUI_BACKEND_H_
