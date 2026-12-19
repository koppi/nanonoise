#ifndef X11DOTOOL_H
#define X11DOTOOL_H

// Qt first: this defines Q_OS_* / Q_WS_* and also makes sure Qt's own headers
// are parsed before any X11 header (Xlib defines macros such as None, Status,
// Bool and True/False that otherwise clash with Qt).
#include <QString>
#include <QStringList>
#include <QHash>
#include <QWidget>

#if defined(Q_OS_MAC)
#include <ApplicationServices/ApplicationServices.h>
#elif defined(Q_OS_WIN)
#include <windows.h>
#include "SendKeys.h"
#elif defined(Q_WS_X11) /* Qt4 */ || defined(Q_OS_LINUX) /* Qt5/Qt6 */
// Only forward declare Xlib's Display here. Including <X11/Xlib.h> in a public
// header would leak its macros into every file that includes this one.
struct _XDisplay;
typedef struct _XDisplay Display;
#endif

class X11DoTool
{

public:

  explicit X11DoTool(QWidget *parent);
  ~X11DoTool();

  void sendKey(QString sequence, bool onoff);

private:
#if defined(Q_OS_MAC)
  // no persistent state needed for CGEvent posting
#elif defined(Q_OS_WIN)
  CSendKeys *sendKeys;
#elif defined(Q_WS_X11) /* Qt4 */ || defined(Q_OS_LINUX) /* Qt5/Qt6 */
  // On X11 we use XTEST. On Wayland there is no X server to talk to, so we
  // create a small virtual keyboard through /dev/uinput instead; the injected
  // events come from the kernel and therefore reach native Wayland clients.
  enum Backend {
    X11Backend,
    UinputBackend,
    NoBackend
  };

  Backend backend;
  Display *dpy;
  int uinputFd;

  bool initX11();
  bool initUinput();
  void sendKeyX11(const QStringList &tokens, bool onoff);
  void sendKeyUinput(const QStringList &tokens, bool onoff);
  static int keysymToEvdevCode(int keysym);
  static bool waylandSession();
#endif
  QWidget *m_parent;

  QHash<QString, QString> symbolmap;

#if defined(Q_OS_MAC)
  static CGKeyCode macKeyCodeForKey(const QString &key);
#endif
};

#endif
