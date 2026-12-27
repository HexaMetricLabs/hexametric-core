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
#include <dwmapi.h> // for DwmSetWindowAttribute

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

// Older headers don't have these values of DWMWINDOWATTRIBUTE
constexpr DWORD kUseImmersiveDarkMode = 20;
constexpr DWORD kCaptionColor = 35;
constexpr DWORD kTextColor = 36;

template <typename T>
void SetWindowAttribute(HWND window, DWORD attribute, T value) {
  // Fails on versions of Windows without the attribute, which is fine
  DwmSetWindowAttribute(window, attribute, &value, sizeof(value));
}

COLORREF ToColorRef(const QColor& color) {
  return RGB(color.red(), color.green(), color.blue());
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

void SystemTheme::colorTitleBar(QWindow* window, const QColor& background,
                                const QColor& text) const {
#ifdef Q_OS_WIN
  // Don't create the window here, because WindowFrame has to prepare it
  if (window == nullptr || window->handle() == nullptr) {
    return;
  }
  const auto handle = reinterpret_cast<HWND>(window->winId());
  SetWindowAttribute<BOOL>(handle, kUseImmersiveDarkMode,
                           background.lightness() < 128);
  SetWindowAttribute(handle, kCaptionColor, ToColorRef(background));
  SetWindowAttribute(handle, kTextColor, ToColorRef(text));
#else
  Q_UNUSED(window)
  Q_UNUSED(background)
  Q_UNUSED(text)
#endif
}

void SystemTheme::Update() {
  if (const bool dark = IsSystemDark(); dark != dark_) {
    dark_ = dark;
    emit darkChanged();
  }
}
} // namespace hexametric::gui
