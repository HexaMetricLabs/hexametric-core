/**
 * @file main.cc
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Entry point of the HexaMetric desktop application.
 * @version 0.1
 * @date 2023-05-20
 *
 * @copyright Copyright (c) 2023 Supersonic Bee LLC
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
// clang-format off
// Before QQuickWindow: windows.h has a macro named pascal, which breaks units.h
#include "hexametric/hexametric-gui/backend.h" // for Backend
// clang-format on

#include <hexametric/hexametric-base/software_version.h> // for GetVersion

#include <QApplication>          // for QApplication
#include <QFont>                 // for QFont
#include <QFontDatabase>         // for QFontDatabase
#include <QLoggingCategory>      // for QLoggingCategory
#include <QQmlApplicationEngine> // for QQmlApplicationEngine
#include <QQmlContext>           // for QQmlContext
#include <QQuickWindow>          // for QQuickWindow
#include <cstdlib>               // for EXIT_FAILURE
#include <iostream>              // for std::cout

#include "hexametric/hexametric-gui/part_item.h"        // for PartItem
#include "hexametric/hexametric-gui/software_version.h" // for GetVersion
#include "hexametric/hexametric-gui/system_theme.h"     // for SystemTheme
#include "hexametric/hexametric-gui/window_frame.h"     // for WindowFrame

namespace {
constexpr auto kQrcPrefix{"qrc:/"};
constexpr auto kQrcAppPrefix{"hexametric/hexametric-gui/"};
} // namespace

int main(int argc, char** argv) {
  // Fusion follows the palette set in QML. The user can still override it.
  if (!qEnvironmentVariableIsSet("QT_QUICK_CONTROLS_STYLE")) {
    qputenv("QT_QUICK_CONTROLS_STYLE", "Fusion");
  }
  QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
  // Don't round scales such as 150 %
  QApplication::setHighDpiScaleFactorRoundingPolicy(
      Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
  QApplication app(argc, argv);
  // Small text is sharper this way
  QQuickWindow::setTextRenderType(QQuickWindow::NativeTextRendering);
  // All its digits have the same width, so that numbers are aligned
  for (const auto* font : {"Regular", "Medium"}) {
    QFontDatabase::addApplicationFont(
        QString(":/HexaMetric/Style/fonts/Roboto-%1.ttf").arg(font));
  }
  QApplication::setFont(QFont("Roboto"));
  // Names the file with the settings
  QApplication::setOrganizationName("HexaMetric");
  QApplication::setApplicationName("hexametric-gui");
  QApplication::setApplicationVersion(hexametric::gui::kSoftwareVersion);
  // Lets the desktop find the name and icon in hexametric.desktop.
  // snapd puts the name of the snap in front
  QApplication::setDesktopFileName(qgetenv("SNAP_NAME") == "hexametric"
                                       ? "hexametric_hexametric"
                                       : "hexametric");

#ifdef NDEBUG
  // Hides console.log in releases. QT_LOGGING_RULES="qml.debug=true" shows it
  QLoggingCategory::setFilterRules("qml.debug=false");
#endif

  std::cout << hexametric::base::GetVersion() << std::endl;
  std::cout << hexametric::gui::GetVersion() << std::endl;

  qmlRegisterType<hexametric::gui::PartItem>("HexaMetric", 1, 0, "PartItem");
  hexametric::gui::Backend hexametric_backend;
  hexametric::gui::SystemTheme system_theme;
  hexametric::gui::WindowFrame window_frame;

  QQmlApplicationEngine app_engine;
  app_engine.addImportPath(kQrcPrefix);

  app_engine.rootContext()->setContextProperty("backend", &hexametric_backend);
  app_engine.rootContext()->setContextProperty("systemTheme", &system_theme);
  app_engine.rootContext()->setContextProperty("windowFrame", &window_frame);

  app_engine.load(QString(kQrcPrefix) + kQrcAppPrefix + "main.qml");
  if (app_engine.rootObjects().isEmpty()) {
    return EXIT_FAILURE;
  }

  return app.exec();
}
