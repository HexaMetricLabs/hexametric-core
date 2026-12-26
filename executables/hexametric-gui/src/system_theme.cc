/**
 * @file system_theme.cc
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Tells QML if the desktop uses dark colors.
 *
 * @copyright Copyright (c) 2023 Supersonic Bee LLC
 * @license This project is released under the MIT license, see LICENSE.
 */
#include "hexametric/hexametric-gui/system_theme.h" // for SystemTheme

#include <QGuiApplication> // for QGuiApplication
#include <QPalette>        // for QPalette

#ifdef Q_OS_WIN
#include <QSettings> // for QSettings
#else
#include <QDBusConnection> // for QDBusConnection
#include <QDBusMessage>    // for QDBusMessage
#include <QDBusVariant>    // for QDBusVariant
#endif

namespace hexametric::gui {
namespace {
bool HasDarkPalette() {
  return QGuiApplication::palette().color(QPalette::Window).lightness() < 128;
}

#ifdef Q_OS_WIN
bool IsSystemDark() {
  const QSettings settings(
      R"(HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Themes\Personalize)",
      QSettings::NativeFormat);
  const auto light = settings.value("AppsUseLightTheme");
  return light.isValid() ? !light.toBool() : HasDarkPalette();
}
#else
bool IsSystemDark() {
  // GNOME, KDE and others share their setting this way
  auto call = QDBusMessage::createMethodCall(
      "org.freedesktop.portal.Desktop", "/org/freedesktop/portal/desktop",
      "org.freedesktop.portal.Settings", "Read");
  call << "org.freedesktop.appearance" << "color-scheme";
  constexpr int kTimeout = 300;
  const auto reply =
      QDBusConnection::sessionBus().call(call, QDBus::Block, kTimeout);
  if (reply.type() == QDBusMessage::ReplyMessage &&
      !reply.arguments().isEmpty()) {
    auto value = reply.arguments().first();
    while (value.canConvert<QDBusVariant>()) {
      value = value.value<QDBusVariant>().variant();
    }
    // 1 is dark, 2 is light and 0 means no preference
    if (const auto scheme = value.toUInt(); scheme == 1 || scheme == 2) {
      return scheme == 1;
    }
  }
  return HasDarkPalette();
}
#endif
} // namespace

SystemTheme::SystemTheme(QObject* parent) : QObject(parent) {
  Update();
  connect(qGuiApp, &QGuiApplication::applicationStateChanged, this,
          [this](Qt::ApplicationState state) {
            if (state == Qt::ApplicationActive) {
              Update();
            }
          });
}

void SystemTheme::Update() {
  if (const bool dark = IsSystemDark(); dark != dark_) {
    dark_ = dark;
    emit darkChanged();
  }
}
} // namespace hexametric::gui
