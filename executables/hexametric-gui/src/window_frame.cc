/**
 * @file window_frame.cc
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Lets the toolbar replace the title bar.
 *
 * @copyright Copyright (c) 2023 Supersonic Bee LLC
 * @license This project is released under the MIT license, see LICENSE.
 */
#include "hexametric/hexametric-gui/window_frame.h" // for WindowFrame

#include <QCoreApplication> // for QCoreApplication
#include <QGuiApplication>  // for QGuiApplication
#include <QMargins>         // for QMargins
#include <QMouseEvent>      // for QMouseEvent
#include <QStyleHints>      // for QStyleHints
#include <QVariant>         // for QVariant
#include <algorithm>        // for any_of

#ifdef Q_OS_WIN
#include <windows.h>
// After windows.h
#include <commctrl.h> // for SetWindowSubclass
#include <shellapi.h> // for SHAppBarMessage
#include <windowsx.h> // for GET_X_LPARAM
#endif

#ifdef Q_OS_WIN
// Qt has the same line in its Windows plugin, which reads the margins
Q_DECLARE_METATYPE(QMargins)
#endif

namespace hexametric::gui {
namespace {
bool Contains(const QQuickItem& item, const QPointF& scene) {
  return item.isVisible() && item.contains(item.mapFromScene(scene));
}

/** Is there something to click at this position? */
bool HasControl(const QQuickItem& item, const QPointF& scene) {
  if (!Contains(item, scene)) {
    return false;
  }
  if (item.acceptedMouseButtons() != Qt::NoButton) {
    return true;
  }
  const auto children = item.childItems();
  return std::any_of(children.begin(), children.end(), [&](const auto* child) {
    return HasControl(*child, scene);
  });
}

/** Menus and dialogs can be on top of the bar */
bool HasPopup(const QQuickWindow& window, const QPointF& scene) {
  for (const auto* overlay : window.contentItem()->childItems()) {
    if (!overlay->inherits("QQuickOverlay") || !overlay->isVisible()) {
      continue;
    }
    for (const auto* popup : overlay->childItems()) {
      if (popup->inherits("QQuickPopupItem") && Contains(*popup, scene)) {
        return true;
      }
    }
  }
  return false;
}

} // namespace

#ifdef Q_OS_WIN
namespace {
// In the order of WindowFrame::Button
constexpr LRESULT kHitTests[] = {HTMINBUTTON, HTMAXBUTTON, HTCLOSE};

int ToButton(WPARAM hit_test) {
  for (int i = 0; i < WindowFrame::kButtonCount; ++i) {
    if (static_cast<LRESULT>(hit_test) == kHitTests[i]) {
      return i;
    }
  }
  return WindowFrame::kNone;
}

/** The desktop needs a free edge to show a taskbar that hides itself */
void LeaveEdgeForTaskbar(HWND handle, RECT* client) {
  MONITORINFO monitor{};
  monitor.cbSize = sizeof(monitor);
  if (!GetMonitorInfoW(MonitorFromWindow(handle, MONITOR_DEFAULTTONEAREST),
                       &monitor)) {
    return;
  }
  constexpr DWORD kGetAutoHideBarEx = 0x0000000b;
  const auto has_taskbar = [&monitor](UINT edge) {
    APPBARDATA data{};
    data.cbSize = sizeof(data);
    data.uEdge = edge;
    data.rc = monitor.rcMonitor;
    return SHAppBarMessage(kGetAutoHideBarEx, &data) != 0;
  };
  constexpr LONG kEdge = 2;
  if (has_taskbar(ABE_TOP)) {
    client->top += kEdge;
  } else if (has_taskbar(ABE_BOTTOM)) {
    client->bottom -= kEdge;
  } else if (has_taskbar(ABE_LEFT)) {
    client->left += kEdge;
  } else if (has_taskbar(ABE_RIGHT)) {
    client->right -= kEdge;
  }
}

void ShowSystemMenu(HWND handle, LPARAM position) {
  const auto menu = GetSystemMenu(handle, FALSE);
  const bool maximized = IsZoomed(handle);
  const auto enable = [menu](UINT command, bool enabled) {
    EnableMenuItem(menu, command,
                   MF_BYCOMMAND | (enabled ? MF_ENABLED : MF_GRAYED));
  };
  enable(SC_RESTORE, maximized);
  enable(SC_MOVE, !maximized);
  enable(SC_SIZE, !maximized);
  enable(SC_MAXIMIZE, !maximized);
  SetMenuDefaultItem(menu, SC_CLOSE, FALSE);
  const auto command = TrackPopupMenu(
      menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, GET_X_LPARAM(position),
      GET_Y_LPARAM(position), 0, handle, nullptr);
  if (command != 0) {
    PostMessageW(handle, WM_SYSCOMMAND, static_cast<WPARAM>(command), 0);
  }
}
} // namespace
#endif

WindowFrame::WindowFrame(QObject* parent) : QObject(parent) {}

bool WindowFrame::IsCustom() {
  const auto platform = QGuiApplication::platformName();
  return platform == "windows" || platform == "xcb" ||
         platform.startsWith("wayland");
}

bool WindowFrame::IsFrameless() {
#ifdef Q_OS_WIN
  return false;
#else
  return IsCustom();
#endif
}

void WindowFrame::SetButtons(int hovered, int pressed) {
  if (hovered != hovered_ || pressed != pressed_) {
    hovered_ = hovered;
    pressed_ = pressed;
    emit buttonsChanged();
  }
}

int WindowFrame::FindButton(const QPointF& scene) const {
  if (!Contains(*buttons_, scene)) {
    return kNone;
  }
  const auto x = buttons_->mapFromScene(scene).x();
  return qBound(0, static_cast<int>(x * kButtonCount / buttons_->width()),
                static_cast<int>(kButtonCount) - 1);
}

bool WindowFrame::IsCaption(const QPointF& scene) const {
  return Contains(*bar_, scene) && FindButton(scene) == kNone &&
         !HasPopup(*window_, scene) && !HasControl(*bar_, scene);
}

void WindowFrame::attach(QQuickWindow* window, QQuickItem* bar,
                         QQuickItem* buttons) {
  if (!IsCustom() || window == nullptr || bar == nullptr ||
      buttons == nullptr || window_) {
    return;
  }
  window_ = window;
  bar_ = bar;
  buttons_ = buttons;
#ifdef Q_OS_WIN
  // Tells Qt that the window has no title bar, or it adds the height of one to
  // every size. Qt reads this when it creates the window
  RECT frame{};
  AdjustWindowRectEx(&frame, WS_OVERLAPPEDWINDOW, FALSE, 0);
  window->setProperty("_q_windowsCustomMargins",
                      QVariant::fromValue(QMargins(0, frame.top, 0, 0)));
  const auto handle = reinterpret_cast<HWND>(window->winId());
  QCoreApplication::instance()->installNativeEventFilter(this);
  // Event filters of Qt don't get the messages of the mouse
  SetWindowSubclass(
      handle,
      [](HWND hwnd, UINT message, WPARAM w_param, LPARAM l_param, UINT_PTR,
         DWORD_PTR frame) -> LRESULT {
        qintptr result = 0;
        if (reinterpret_cast<WindowFrame*>(frame)->HandleMessage(
                reinterpret_cast<quintptr>(hwnd), message, w_param, l_param,
                &result)) {
          return result;
        }
        return DefSubclassProc(hwnd, message, w_param, l_param);
      },
      0, reinterpret_cast<DWORD_PTR>(this));
  // Qt still has the size of the window with a title bar, and only a new size
  // makes it look again
  RECT outer{};
  GetWindowRect(handle, &outer);
  for (const int extra : {1, 0}) {
    SetWindowPos(handle, nullptr, 0, 0, outer.right - outer.left,
                 outer.bottom - outer.top + extra,
                 SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
  }
#else
  window->setFlag(Qt::FramelessWindowHint);
  window->installEventFilter(this);
#endif
}

void WindowFrame::click(int button) {
  // Not while the event of the mouse is still being handled
  QMetaObject::invokeMethod(
      this,
      [this, button] {
        if (!window_) {
          return;
        }
#ifdef Q_OS_WIN
        const auto handle = reinterpret_cast<HWND>(window_->winId());
        if (button == kClose) {
          window_->close();
        } else {
          // WM_SYSCOMMAND does nothing while its entry in the menu is disabled
          ShowWindow(handle, button == kMinimize ? SW_MINIMIZE
                             : IsZoomed(handle)  ? SW_RESTORE
                                                 : SW_MAXIMIZE);
        }
#else
        if (button == kMinimize) {
          window_->showMinimized();
        } else if (button == kClose) {
          window_->close();
        } else if (button == kMaximize) {
          if (window_->windowStates().testFlag(Qt::WindowMaximized)) {
            window_->showNormal();
          } else {
            window_->showMaximized();
          }
        }
#endif
      },
      Qt::QueuedConnection);
}

Qt::Edges WindowFrame::FindEdges(const QPointF& scene) const {
  Qt::Edges edges;
  if (window_->windowStates() & (Qt::WindowMaximized | Qt::WindowFullScreen)) {
    return edges;
  }
  constexpr qreal kBorder = 5;
  // Corners are easier to hit than the thin border
  constexpr qreal kCorner = 12;
  const qreal left = scene.x();
  const qreal right = window_->width() - scene.x();
  const qreal top = scene.y();
  const qreal bottom = window_->height() - scene.y();
  if (qMin(qMin(left, right), qMin(top, bottom)) >= kBorder) {
    return edges;
  }
  edges.setFlag(Qt::LeftEdge, left < kCorner);
  edges.setFlag(Qt::RightEdge, right <= kCorner);
  edges.setFlag(Qt::TopEdge, top < kCorner);
  edges.setFlag(Qt::BottomEdge, bottom <= kCorner);
  return edges;
}

void WindowFrame::UpdateCursor(Qt::Edges edges) {
  if (edges == edges_) {
    return;
  }
  edges_ = edges;
  const bool horizontal = edges & (Qt::LeftEdge | Qt::RightEdge);
  const bool vertical = edges & (Qt::TopEdge | Qt::BottomEdge);
  if (horizontal && vertical) {
    const bool falling = edges == (Qt::LeftEdge | Qt::TopEdge) ||
                         edges == (Qt::RightEdge | Qt::BottomEdge);
    window_->setCursor(falling ? Qt::SizeFDiagCursor : Qt::SizeBDiagCursor);
  } else if (horizontal) {
    window_->setCursor(Qt::SizeHorCursor);
  } else if (vertical) {
    window_->setCursor(Qt::SizeVerCursor);
  } else {
    window_->unsetCursor();
  }
}

bool WindowFrame::eventFilter(QObject* object, QEvent* event) {
  if (object != window_ || !bar_ || !buttons_) {
    return false;
  }
  switch (event->type()) {
    case QEvent::MouseMove: {
      const auto& mouse = *static_cast<QMouseEvent*>(event);
      const auto position = mouse.localPos();
      if (caption_pressed_ && mouse.buttons().testFlag(Qt::LeftButton)) {
        if ((position - press_position_).manhattanLength() >=
            QGuiApplication::styleHints()->startDragDistance()) {
          caption_pressed_ = false;
          window_->startSystemMove();
        }
        return false;
      }
      caption_pressed_ = false;
      if (mouse.buttons() == Qt::NoButton) {
        UpdateCursor(FindEdges(position));
        SetButtons(edges_ ? kNone : FindButton(position), kNone);
      } else if (pressed_ != kNone) {
        // A button that was left while it was pressed doesn't do anything
        const int button = FindButton(position);
        SetButtons(button, button == pressed_ ? pressed_ : kNone);
      }
      return false;
    }
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonDblClick: {
      const auto& mouse = *static_cast<QMouseEvent*>(event);
      caption_pressed_ = false;
      if (mouse.button() != Qt::LeftButton) {
        return false;
      }
      const auto position = mouse.localPos();
      if (const auto edges = FindEdges(position)) {
        window_->startSystemResize(edges);
        return true;
      }
      if (const int button = FindButton(position); button != kNone) {
        SetButtons(button, button);
        return true;
      }
      if (IsCaption(position)) {
        if (event->type() == QEvent::MouseButtonDblClick) {
          click(kMaximize);
          return true;
        }
        caption_pressed_ = true;
        press_position_ = position;
      }
      // Lets open menus close
      return false;
    }
    case QEvent::MouseButtonRelease: {
      const auto& mouse = *static_cast<QMouseEvent*>(event);
      caption_pressed_ = false;
      if (mouse.button() != Qt::LeftButton || pressed_ == kNone) {
        return false;
      }
      const int button = FindButton(mouse.localPos());
      const bool clicked = button == pressed_;
      SetButtons(button, kNone);
      if (clicked) {
        click(button);
      }
      return true;
    }
    case QEvent::Leave:
      UpdateCursor({});
      SetButtons(kNone, kNone);
      return false;
    default:
      return false;
  }
}

bool WindowFrame::nativeEventFilter(const QByteArray& type, void* message,
                                    long* result) {
#ifdef Q_OS_WIN
  // Qt measures the borders around this message, so it has to be handled here
  const auto& event = *static_cast<MSG*>(message);
  if (type != "windows_generic_MSG" || event.message != WM_NCCALCSIZE ||
      event.wParam == FALSE || result == nullptr || !window_ ||
      event.hwnd != reinterpret_cast<HWND>(window_->winId())) {
    return false;
  }
  // Keep the borders on the other sides, which are invisible
  auto* client = &reinterpret_cast<NCCALCSIZE_PARAMS*>(event.lParam)->rgrc[0];
  const RECT window = *client;
  DefWindowProcW(event.hwnd, event.message, event.wParam, event.lParam);
  client->top = window.top;
  if (IsZoomed(event.hwnd)) {
    // The borders of a maximized window are outside of the screen
    client->top += client->left - window.left;
    LeaveEdgeForTaskbar(event.hwnd, client);
  }
  *result = 0;
  return true;
#else
  Q_UNUSED(type)
  Q_UNUSED(message)
  Q_UNUSED(result)
  return false;
#endif
}

#ifdef Q_OS_WIN
bool WindowFrame::HandleMessage(quintptr window, unsigned int message,
                                quintptr w_param, qintptr l_param,
                                qintptr* result) {
  if (!window_ || !bar_ || !buttons_) {
    return false;
  }
  const auto handle = reinterpret_cast<HWND>(window);
  switch (message) {
    case WM_NCHITTEST: {
      *result = DefWindowProcW(handle, message, w_param, l_param);
      // It expects its own title bar, so only its other borders are right
      if (*result == HTNOWHERE ||
          (*result >= HTLEFT && *result <= HTBOTTOMRIGHT && *result != HTTOP)) {
        return true;
      }
      *result = HTCLIENT;
      POINT point{GET_X_LPARAM(l_param), GET_Y_LPARAM(l_param)};
      ScreenToClient(handle, &point);
      const auto scale = window_->devicePixelRatio();
      const QPointF scene(point.x / scale, point.y / scale);
      constexpr qreal kResizeBorder = 4;
      if (!IsZoomed(handle) && scene.y() < kResizeBorder) {
        *result = HTTOP;
      } else if (const int button = FindButton(scene); button != kNone) {
        *result = kHitTests[button];
      } else if (IsCaption(scene)) {
        *result = HTCAPTION;
      }
      return true;
    }
    case WM_NCMOUSEMOVE: {
      const int button = ToButton(w_param);
      // A button that was left while it was pressed doesn't do anything
      SetButtons(button, button == pressed_ ? pressed_ : kNone);
      TRACKMOUSEEVENT track{};
      track.cbSize = sizeof(track);
      track.dwFlags = TME_LEAVE | TME_NONCLIENT;
      track.hwndTrack = handle;
      TrackMouseEvent(&track);
      // Windows would draw its own old buttons
      *result = 0;
      return button != kNone;
    }
    case WM_NCMOUSELEAVE:
    case WM_MOUSEMOVE:
      SetButtons(kNone, kNone);
      return false;
    case WM_NCLBUTTONDOWN:
    case WM_NCLBUTTONDBLCLK: {
      const int button = ToButton(w_param);
      if (button == kNone) {
        emit captionPressed();
        if (message == WM_NCLBUTTONDBLCLK && w_param == HTCAPTION) {
          click(kMaximize);
          return true;
        }
        return false;
      }
      SetButtons(button, button);
      *result = 0;
      return true;
    }
    case WM_NCLBUTTONUP: {
      const int button = ToButton(w_param);
      if (button == kNone) {
        return false;
      }
      const bool clicked = button == pressed_;
      SetButtons(button, kNone);
      if (clicked) {
        click(button);
      }
      *result = 0;
      return true;
    }
    case WM_NCRBUTTONUP:
      if (w_param != HTCAPTION) {
        return false;
      }
      ShowSystemMenu(handle, l_param);
      *result = 0;
      return true;
    default:
      return false;
  }
}
#endif
} // namespace hexametric::gui
