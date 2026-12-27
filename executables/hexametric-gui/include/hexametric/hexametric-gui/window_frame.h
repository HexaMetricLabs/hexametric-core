/**
 * @file window_frame.h
 * @author Mergim Halimi (m.halimi123@gmail.com)
 * @brief Lets the toolbar replace the title bar on Windows.
 *
 * @copyright Copyright (c) 2023 Supersonic Bee LLC
 * @license This project is released under the MIT license, see LICENSE.
 */
#ifndef HEXAMETRIC_GUI_WINDOW_FRAME_H_
#define HEXAMETRIC_GUI_WINDOW_FRAME_H_
#include <QAbstractNativeEventFilter> // for QAbstractNativeEventFilter
#include <QObject>                    // for QObject
#include <QPointer>                   // for QPointer
#include <QQuickItem>                 // for QQuickItem
#include <QQuickWindow>               // for QQuickWindow

namespace hexametric::gui {
/**
 * @brief Removes the title bar and lets the toolbar do its work, so that the
 * application looks the same on Windows and Linux
 *
 * On Windows it stays a normal window for the system, which still moves,
 * resizes and snaps it and draws the shadow. Windows needs to handle the mouse
 * on the window buttons for its snap layouts, so QML only draws them. On Linux
 * the window has no frame, and the desktop moves and resizes it on request.
 */
class WindowFrame : public QObject, public QAbstractNativeEventFilter {
  Q_OBJECT
  // False without a desktop, such as on an embedded device
  Q_PROPERTY(bool custom READ IsCustom CONSTANT)
  // Without a frame of the system, the application draws the outline
  Q_PROPERTY(bool frameless READ IsFrameless CONSTANT)
  Q_PROPERTY(int hoveredButton READ GetHoveredButton NOTIFY buttonsChanged)
  Q_PROPERTY(int pressedButton READ GetPressedButton NOTIFY buttonsChanged)

 public:
  /** @brief The window buttons from left to right */
  enum Button { kNone = -1, kMinimize, kMaximize, kClose, kButtonCount };

  explicit WindowFrame(QObject* parent = nullptr);

  [[nodiscard]] static bool IsCustom();
  [[nodiscard]] static bool IsFrameless();
  [[nodiscard]] int GetHoveredButton() const { return hovered_; }
  [[nodiscard]] int GetPressedButton() const { return pressed_; }

  /**
   * @brief Call this before the window is shown
   *
   * @param bar moves the window, except where it has controls
   * @param buttons the window buttons, which all have the same width
   */
  Q_INVOKABLE void attach(QQuickWindow* window, QQuickItem* bar,
                          QQuickItem* buttons);
  Q_INVOKABLE void click(int button);

  bool nativeEventFilter(const QByteArray& type, void* message,
                         long* result) override;
  bool eventFilter(QObject* object, QEvent* event) override;

 signals:
  void buttonsChanged();
  /** @brief Only on Windows, where the bar gets no mouse events */
  void captionPressed();

 private:
#ifdef Q_OS_WIN
  /** @return true if the message must not reach Qt */
  bool HandleMessage(quintptr window, unsigned int message, quintptr w_param,
                     qintptr l_param, qintptr* result);
#endif
  void SetButtons(int hovered, int pressed);
  [[nodiscard]] int FindButton(const QPointF& scene) const;
  [[nodiscard]] bool IsCaption(const QPointF& scene) const;
  [[nodiscard]] Qt::Edges FindEdges(const QPointF& scene) const;
  void UpdateCursor(Qt::Edges edges);

  QPointer<QQuickWindow> window_;
  QPointer<QQuickItem> bar_;
  QPointer<QQuickItem> buttons_;
  int hovered_{kNone};
  int pressed_{kNone};
  bool caption_pressed_{false};
  QPointF press_position_;
  Qt::Edges edges_;
};
} // namespace hexametric::gui
#endif // HEXAMETRIC_GUI_WINDOW_FRAME_H_
