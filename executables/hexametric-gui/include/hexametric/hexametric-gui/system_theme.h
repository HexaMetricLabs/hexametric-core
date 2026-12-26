/**
 * @file system_theme.h
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Tells QML if the desktop uses dark colors.
 *
 * @copyright Copyright (c) 2023 Supersonic Bee LLC
 * @license This project is released under the MIT license, see LICENSE.
 */
#ifndef HEXAMETRIC_GUI_SYSTEM_THEME_H_
#define HEXAMETRIC_GUI_SYSTEM_THEME_H_
#include <QObject> // for QObject

namespace hexametric::gui {
/**
 * @brief Qt 5 doesn't know the color scheme of the desktop, so ask the system
 * at the start and whenever the user comes back to the application
 */
class SystemTheme : public QObject {
  Q_OBJECT
  Q_PROPERTY(bool dark READ IsDark NOTIFY darkChanged)

 public:
  explicit SystemTheme(QObject* parent = nullptr);

  [[nodiscard]] bool IsDark() const { return dark_; }

 signals:
  void darkChanged();

 private:
  void Update();

  bool dark_{true};
};
} // namespace hexametric::gui
#endif // HEXAMETRIC_GUI_SYSTEM_THEME_H_
