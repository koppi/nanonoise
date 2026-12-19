#include <QDebug>
#include <QStringList>

#include "X11DoTool.h"

#if defined(Q_OS_MAC)
#include <ApplicationServices/ApplicationServices.h>
#include <Carbon/Carbon.h> // for kVK_* constants
#elif defined(Q_OS_WIN)
#include <windows.h>
#elif defined(Q_WS_X11) /* Qt4 */ || defined(Q_OS_LINUX) /* Qt5/Qt6 */
  #include <X11/extensions/XTest.h>
  #define XK_MISCELLANY
  #define XK_LATIN1
  #include <X11/keysymdef.h>

  #include <fcntl.h>
  #include <unistd.h>
  #include <sys/time.h>
  #include <cerrno>
  #include <cstring>
  #include <cstdlib>
  #include <linux/uinput.h>
  #include <linux/input-event-codes.h>
#endif

X11DoTool::X11DoTool(QWidget *parent)
#if defined(Q_OS_MAC)
  : m_parent(parent)
#elif defined(Q_OS_WIN)
  : sendKeys(NULL), m_parent(parent)
#elif defined(Q_WS_X11) /* Qt4 */ || defined(Q_OS_LINUX) /* Qt5/Qt6 */
  : backend(NoBackend), dpy(NULL), uinputFd(-1), m_parent(parent)
#endif
{
#if defined(Q_OS_MAC)
  // No global setup required for CGEvent-based key posting.
#elif defined(Q_OS_WIN)
  sendKeys = new CSendKeys();
#elif defined(Q_WS_X11) /* Qt4 */ || defined(Q_OS_LINUX) /* Qt5/Qt6 */

  if (waylandSession()) {
    // Native Wayland sessions have no X server for XTEST. A virtual keyboard
    // created through uinput works with every compositor because the events
    // originate in the kernel.
    if (initUinput()) {
      backend = UinputBackend;
    } else if (initX11()) {
      // XWayland may still be available as a fallback.
      backend = X11Backend;
    }
  } else if (initX11()) {
    backend = X11Backend;
  }

  if (backend == NoBackend) {
    qWarning() << "Warning: no backend available for synthetic key events; "
                  "MIDI-to-key mapping will be inactive.";
  }
#endif


#if defined(Q_OS_MAC)
  // Map Renoise/X11-style key names to macOS key names we understand.
  symbolmap.insert("Alt", "Option");
  symbolmap.insert("RAlt", "Option");
  symbolmap.insert("Ctrl", "Control");
  symbolmap.insert("Shift", "Shift");
  symbolmap.insert("RShift", "Shift");
  symbolmap.insert("Space", "Space");
  symbolmap.insert("NumpadEqual", "Equal");
  symbolmap.insert("Numpad0", "Numpad0");
  symbolmap.insert("Numpad1", "Numpad1");
  symbolmap.insert("Numpad2", "Numpad2");
  symbolmap.insert("Numpad3", "Numpad3");
  symbolmap.insert("Numpad4", "Numpad4");
  symbolmap.insert("Numpad5", "Numpad5");
  symbolmap.insert("Numpad6", "Numpad6");
  symbolmap.insert("Numpad7", "Numpad7");
  symbolmap.insert("Numpad8", "Numpad8");
  symbolmap.insert("Numpad9", "Numpad9");
  symbolmap.insert("NumpadDivide", "NumpadDivide");
  symbolmap.insert("NumpadEnter", "NumpadEnter");
  symbolmap.insert("NumpadMinus", "NumpadMinus");
  symbolmap.insert("NumpadMultiply", "NumpadMultiply");
  symbolmap.insert("NumpadPlus", "NumpadPlus");
  symbolmap.insert("Comma", "Comma");
  symbolmap.insert("Capital", "CapsLock");
  symbolmap.insert("Minus", "Minus");
  symbolmap.insert("Plus", "Equal");
  symbolmap.insert("Backslash", "Backslash");
  symbolmap.insert("Grave", "Grave");
  symbolmap.insert("Scroll", "ScrollLock");
  symbolmap.insert("control", "Control");
  symbolmap.insert("meta", "Command");
  symbolmap.insert("super", "Command");
  symbolmap.insert("Win", "Command");
#elif defined(Q_WS_X11) /* Qt4 */ || defined(Q_OS_LINUX) /* Qt5 */
  symbolmap.insert("Alt", "Alt_L");
  symbolmap.insert("RAlt", "Alt_R");
  symbolmap.insert("Ctrl", "Control_L");
  symbolmap.insert("Shift", "Shift_L");
  symbolmap.insert("RShift", "Shift_R");
  symbolmap.insert("Space", "space");
  symbolmap.insert("NumpadEqual", "KP_Equal");
  symbolmap.insert("Numpad0", "KP_0");
  symbolmap.insert("Numpad1", "KP_1");
  symbolmap.insert("Numpad2", "KP_2");
  symbolmap.insert("Numpad3", "KP_3");
  symbolmap.insert("Numpad4", "KP_4");
  symbolmap.insert("Numpad5", "KP_5");
  symbolmap.insert("Numpad6", "KP_6");
  symbolmap.insert("Numpad7", "KP_7");
  symbolmap.insert("Numpad8", "KP_8");
  symbolmap.insert("Numpad9", "KP_9");
  symbolmap.insert("NumpadDivide", "KP_Divide");
  symbolmap.insert("NumpadEnter", "KP_Enter");
  symbolmap.insert("NumpadEqual", "KP_Equal");
  symbolmap.insert("NumpadMinus", "KP_Subtract");
  symbolmap.insert("NumpadMultiply", "KP_Multiply");
  symbolmap.insert("NumpadPlus", "KP_Add");
  symbolmap.insert("Comma", "comma");
  symbolmap.insert("Capital", "Caps_Lock");
  symbolmap.insert("Minus", "minus");
  symbolmap.insert("Plus", "plus");

  symbolmap.insert("Backslash", "backslash");
  symbolmap.insert("Grave", "grave");

  symbolmap.insert("Scroll", "Scroll_Lock");

  // TODO add more mappings here
  symbolmap.insert("control", "Control_L");
  symbolmap.insert("meta", "Meta_L");
  symbolmap.insert("super", "Super_L");
#elif defined(Q_OS_WIN)
  // The Windows helper below understands the Renoise/X11-style key names
  // directly, so only aliases need to be mapped here.
  symbolmap.insert("RAlt", "Alt");
  symbolmap.insert("RShift", "Shift");
  symbolmap.insert("control", "Ctrl");
  symbolmap.insert("meta", "Win");
  symbolmap.insert("super", "Win");
  symbolmap.insert("Capital", "CapsLock");
  symbolmap.insert("Scroll", "ScrollLock");
#endif
}

X11DoTool::~X11DoTool()
{
#if defined(Q_OS_MAC)
  // nothing to release
#elif defined(Q_OS_WIN)
  delete sendKeys;
#elif defined(Q_WS_X11) /* Qt4 */ || defined(Q_OS_LINUX) /* Qt5/Qt6 */
  if (uinputFd >= 0) {
    ioctl(uinputFd, UI_DEV_DESTROY);
    close(uinputFd);
    uinputFd = -1;
  }
  if (dpy) {
    XCloseDisplay(dpy);
    dpy = NULL;
  }
#endif
}

#if defined(Q_WS_X11) /* Qt4 */ || defined(Q_OS_LINUX) /* Qt5/Qt6 */

bool X11DoTool::waylandSession()
{
  const QByteArray sessionType = qgetenv("XDG_SESSION_TYPE");
  if (!sessionType.isEmpty()) {
    return sessionType == "wayland";
  }
  return !qgetenv("WAYLAND_DISPLAY").isEmpty();
}

bool X11DoTool::initX11()
{
  dpy = XOpenDisplay(NULL);
  if (!dpy) {
    qWarning() << "Cannot open X11 display" << XDisplayName(NULL);
    return false;
  }

  int dummy;
  if (!XTestQueryExtension(dpy, &dummy, &dummy, &dummy, &dummy)) {
    qWarning() << "No XTEST extension available on display"
               << XDisplayName(NULL);
    XCloseDisplay(dpy);
    dpy = NULL;
    return false;
  }
  return true;
}

bool X11DoTool::initUinput()
{
  uinputFd = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
  if (uinputFd < 0) {
    qWarning() << "Cannot open /dev/uinput:" << strerror(errno)
               << "- synthetic input on Wayland needs access to /dev/uinput"
                  " (usually membership of the 'input' group).";
    return false;
  }

  if (ioctl(uinputFd, UI_SET_EVBIT, EV_KEY) < 0) {
    qWarning() << "uinput: cannot enable EV_KEY:" << strerror(errno);
    close(uinputFd);
    uinputFd = -1;
    return false;
  }

  // The set of keys the user maps is configurable, so enable them all.
  for (int code = 0; code <= KEY_MAX; ++code) {
    ioctl(uinputFd, UI_SET_KEYBIT, code);
  }

  struct uinput_setup setup;
  memset(&setup, 0, sizeof(setup));
  setup.id.bustype = BUS_USB;
  setup.id.vendor  = 0x1d6b; // Linux Foundation
  setup.id.product = 0x0001;
  setup.id.version = 1;
  qstrncpy(setup.name, "nanonoise virtual keyboard", sizeof(setup.name));

  if (ioctl(uinputFd, UI_DEV_SETUP, &setup) < 0) {
    qWarning() << "uinput: UI_DEV_SETUP failed:" << strerror(errno);
    close(uinputFd);
    uinputFd = -1;
    return false;
  }

  if (ioctl(uinputFd, UI_DEV_CREATE) < 0) {
    qWarning() << "uinput: UI_DEV_CREATE failed:" << strerror(errno);
    close(uinputFd);
    uinputFd = -1;
    return false;
  }

  return true;
}

// Translate an X11 keysym (as produced by XStringToKeysym) to the matching
// Linux evdev key code understood by uinput. Returns -1 when unsupported.
int X11DoTool::keysymToEvdevCode(int keysym)
{
  if (keysym >= XK_a && keysym <= XK_z) return KEY_A + (keysym - XK_a);
  if (keysym >= XK_A && keysym <= XK_Z) return KEY_A + (keysym - XK_A);
  if (keysym >= XK_0 && keysym <= XK_9) return KEY_0 + (keysym - XK_0);
  if (keysym >= XK_F1 && keysym <= XK_F24) return KEY_F1 + (keysym - XK_F1);
  if (keysym >= XK_KP_0 && keysym <= XK_KP_9) return KEY_KP0 + (keysym - XK_KP_0);

  switch (keysym) {
    case XK_space:       return KEY_SPACE;
    case XK_Return:      return KEY_ENTER;
    case XK_Tab:         return KEY_TAB;
    case XK_BackSpace:   return KEY_BACKSPACE;
    case XK_Escape:      return KEY_ESC;
    case XK_Delete:      return KEY_DELETE;
    case XK_Home:        return KEY_HOME;
    case XK_End:         return KEY_END;
    case XK_Page_Up:     return KEY_PAGEUP;
    case XK_Page_Down:   return KEY_PAGEDOWN;
    case XK_Left:        return KEY_LEFT;
    case XK_Right:       return KEY_RIGHT;
    case XK_Up:          return KEY_UP;
    case XK_Down:        return KEY_DOWN;
    case XK_Alt_L:       return KEY_LEFTALT;
    case XK_Alt_R:       return KEY_RIGHTALT;
    case XK_Control_L:   return KEY_LEFTCTRL;
    case XK_Control_R:   return KEY_RIGHTCTRL;
    case XK_Shift_L:     return KEY_LEFTSHIFT;
    case XK_Shift_R:     return KEY_RIGHTSHIFT;
    case XK_Meta_L:
    case XK_Super_L:     return KEY_LEFTMETA;
    case XK_Meta_R:
    case XK_Super_R:     return KEY_RIGHTMETA;
    case XK_Caps_Lock:   return KEY_CAPSLOCK;
    case XK_Scroll_Lock: return KEY_SCROLLLOCK;
    case XK_Num_Lock:    return KEY_NUMLOCK;
    case XK_comma:       return KEY_COMMA;
    case XK_period:      return KEY_DOT;
    case XK_slash:       return KEY_SLASH;
    case XK_semicolon:   return KEY_SEMICOLON;
    case XK_apostrophe:  return KEY_APOSTROPHE;
    case XK_bracketleft: return KEY_LEFTBRACE;
    case XK_bracketright:return KEY_RIGHTBRACE;
    case XK_backslash:   return KEY_BACKSLASH;
    case XK_grave:       return KEY_GRAVE;
    case XK_minus:       return KEY_MINUS;
    case XK_equal:       return KEY_EQUAL;
    case XK_KP_Enter:    return KEY_KPENTER;
    case XK_KP_Divide:   return KEY_KPSLASH;
    case XK_KP_Multiply: return KEY_KPASTERISK;
    case XK_KP_Subtract: return KEY_KPMINUS;
    case XK_KP_Add:      return KEY_KPPLUS;
    case XK_KP_Equal:    return KEY_KPEQUAL;
    case XK_KP_Decimal:  return KEY_KPDOT;
    default: break;
  }
  return -1;
}

void X11DoTool::sendKeyX11(const QStringList &tokens, bool onoff)
{
  if (!dpy) return;

  QList<int> keys;
  for (int i = 0; i < tokens.size(); ++i) {
    QString tok = tokens.at(i);
    if (symbolmap.contains(tok)) {
      tok = symbolmap.value(tok);
    }

    const int keysym = XStringToKeysym(tok.toLocal8Bit().constData());
    if (keysym == NoSymbol) {
      qDebug() << "(symbol) No such key name '" << tok << "'. Ignoring it.";
      continue;
    }

    const int code = XKeysymToKeycode(dpy, keysym);
    if (code == 0) {
      qDebug() << "No such key '" << tok << "'. Ignoring it.";
      continue;
    }
    keys.append(code);
  }

  if (onoff) {
    for (int i = 0; i < keys.size(); ++i) {
      XTestFakeKeyEvent(dpy, keys.at(i), True, CurrentTime);
    }
  } else {
    for (int i = keys.size() - 1; i >= 0; --i) {
      XTestFakeKeyEvent(dpy, keys.at(i), False, CurrentTime);
    }
  }
  XFlush(dpy);
}

void X11DoTool::sendKeyUinput(const QStringList &tokens, bool onoff)
{
  if (uinputFd < 0) return;

  QList<int> keys;
  for (int i = 0; i < tokens.size(); ++i) {
    QString tok = tokens.at(i);
    if (symbolmap.contains(tok)) {
      tok = symbolmap.value(tok);
    }

    const int keysym = XStringToKeysym(tok.toLocal8Bit().constData());
    if (keysym == NoSymbol) {
      qDebug() << "(symbol) No such key name '" << tok << "'. Ignoring it.";
      continue;
    }

    const int code = keysymToEvdevCode(keysym);
    if (code < 0) {
      qDebug() << "No evdev key code for '" << tok << "'. Ignoring it.";
      continue;
    }
    keys.append(code);
  }

  struct input_event ev;
  const auto emitEvent = [this, &ev](int type, int code, int value) {
    memset(&ev, 0, sizeof(ev));
    gettimeofday(&ev.time, NULL);
    ev.type = type;
    ev.code = code;
    ev.value = value;
    if (write(uinputFd, &ev, sizeof(ev)) != (ssize_t)sizeof(ev)) {
      qWarning() << "uinput write failed:" << strerror(errno);
    }
  };

  if (onoff) {
    for (int i = 0; i < keys.size(); ++i) {
      emitEvent(EV_KEY, keys.at(i), 1); // press
    }
  } else {
    for (int i = keys.size() - 1; i >= 0; --i) {
      emitEvent(EV_KEY, keys.at(i), 0); // release
    }
  }
  emitEvent(EV_SYN, SYN_REPORT, 0);
}

#endif // Qt4/Qt5/Qt6 X11

#if defined(Q_OS_MAC)
static bool isMacModifier(const QString &k, CGEventFlags &flag, CGKeyCode &code)
{
  QString key = k.toLower();
  if (key == "shift")   { flag = kCGEventFlagMaskShift;   code = (CGKeyCode)kVK_Shift;   return true; }
  if (key == "control") { flag = kCGEventFlagMaskControl; code = (CGKeyCode)kVK_Control; return true; }
  if (key == "option")  { flag = kCGEventFlagMaskAlternate; code = (CGKeyCode)kVK_Option; return true; }
  if (key == "command") { flag = kCGEventFlagMaskCommand; code = (CGKeyCode)kVK_Command; return true; }
  if (key == "capslock") { flag = kCGEventFlagMaskAlphaShift; code = (CGKeyCode)kVK_CapsLock; return true; }
  return false;
}

CGKeyCode X11DoTool::macKeyCodeForKey(const QString &keyIn)
{
  QString key = keyIn;
  // single letters
  if (key.length() == 1) {
    QChar c = key.at(0).toLower();
    switch (c.toLatin1()) {
      case 'a': return (CGKeyCode)kVK_ANSI_A;
      case 'b': return (CGKeyCode)kVK_ANSI_B;
      case 'c': return (CGKeyCode)kVK_ANSI_C;
      case 'd': return (CGKeyCode)kVK_ANSI_D;
      case 'e': return (CGKeyCode)kVK_ANSI_E;
      case 'f': return (CGKeyCode)kVK_ANSI_F;
      case 'g': return (CGKeyCode)kVK_ANSI_G;
      case 'h': return (CGKeyCode)kVK_ANSI_H;
      case 'i': return (CGKeyCode)kVK_ANSI_I;
      case 'j': return (CGKeyCode)kVK_ANSI_J;
      case 'k': return (CGKeyCode)kVK_ANSI_K;
      case 'l': return (CGKeyCode)kVK_ANSI_L;
      case 'm': return (CGKeyCode)kVK_ANSI_M;
      case 'n': return (CGKeyCode)kVK_ANSI_N;
      case 'o': return (CGKeyCode)kVK_ANSI_O;
      case 'p': return (CGKeyCode)kVK_ANSI_P;
      case 'q': return (CGKeyCode)kVK_ANSI_Q;
      case 'r': return (CGKeyCode)kVK_ANSI_R;
      case 's': return (CGKeyCode)kVK_ANSI_S;
      case 't': return (CGKeyCode)kVK_ANSI_T;
      case 'u': return (CGKeyCode)kVK_ANSI_U;
      case 'v': return (CGKeyCode)kVK_ANSI_V;
      case 'w': return (CGKeyCode)kVK_ANSI_W;
      case 'x': return (CGKeyCode)kVK_ANSI_X;
      case 'y': return (CGKeyCode)kVK_ANSI_Y;
      case 'z': return (CGKeyCode)kVK_ANSI_Z;
      case '0': return (CGKeyCode)kVK_ANSI_0;
      case '1': return (CGKeyCode)kVK_ANSI_1;
      case '2': return (CGKeyCode)kVK_ANSI_2;
      case '3': return (CGKeyCode)kVK_ANSI_3;
      case '4': return (CGKeyCode)kVK_ANSI_4;
      case '5': return (CGKeyCode)kVK_ANSI_5;
      case '6': return (CGKeyCode)kVK_ANSI_6;
      case '7': return (CGKeyCode)kVK_ANSI_7;
      case '8': return (CGKeyCode)kVK_ANSI_8;
      case '9': return (CGKeyCode)kVK_ANSI_9;
      case '-': return (CGKeyCode)kVK_ANSI_Minus;
      case '=': return (CGKeyCode)kVK_ANSI_Equal;
      case '[': return (CGKeyCode)kVK_ANSI_LeftBracket;
      case ']': return (CGKeyCode)kVK_ANSI_RightBracket;
      case '\\': return (CGKeyCode)kVK_ANSI_Backslash;
      case ';': return (CGKeyCode)kVK_ANSI_Semicolon;
      case '\'': return (CGKeyCode)kVK_ANSI_Quote;
      case ',': return (CGKeyCode)kVK_ANSI_Comma;
      case '.': return (CGKeyCode)kVK_ANSI_Period;
      case '/': return (CGKeyCode)kVK_ANSI_Slash;
      case '`': return (CGKeyCode)kVK_ANSI_Grave;
      case ' ': return (CGKeyCode)kVK_Space;
      default: break;
    }
  }

  QString k = key.toLower();
  if (k == "return" || k == "enter") return (CGKeyCode)kVK_Return;
  if (k == "tab") return (CGKeyCode)kVK_Tab;
  if (k == "space") return (CGKeyCode)kVK_Space;
  if (k == "delete" || k == "backspace") return (CGKeyCode)kVK_Delete;
  if (k == "forwarddelete") return (CGKeyCode)kVK_ForwardDelete;
  if (k == "escape" || k == "esc") return (CGKeyCode)kVK_Escape;
  if (k == "left") return (CGKeyCode)kVK_LeftArrow;
  if (k == "right") return (CGKeyCode)kVK_RightArrow;
  if (k == "down") return (CGKeyCode)kVK_DownArrow;
  if (k == "up") return (CGKeyCode)kVK_UpArrow;
  if (k == "home") return (CGKeyCode)kVK_Home;
  if (k == "end") return (CGKeyCode)kVK_End;
  if (k == "pageup" || k == "prior") return (CGKeyCode)kVK_PageUp;
  if (k == "pagedown" || k == "next") return (CGKeyCode)kVK_PageDown;
  if (k == "f1") return (CGKeyCode)kVK_F1;
  if (k == "f2") return (CGKeyCode)kVK_F2;
  if (k == "f3") return (CGKeyCode)kVK_F3;
  if (k == "f4") return (CGKeyCode)kVK_F4;
  if (k == "f5") return (CGKeyCode)kVK_F5;
  if (k == "f6") return (CGKeyCode)kVK_F6;
  if (k == "f7") return (CGKeyCode)kVK_F7;
  if (k == "f8") return (CGKeyCode)kVK_F8;
  if (k == "f9") return (CGKeyCode)kVK_F9;
  if (k == "f10") return (CGKeyCode)kVK_F10;
  if (k == "f11") return (CGKeyCode)kVK_F11;
  if (k == "f12") return (CGKeyCode)kVK_F12;
  if (k == "f13") return (CGKeyCode)kVK_F13;
  if (k == "f14") return (CGKeyCode)kVK_F14;
  if (k == "f15") return (CGKeyCode)kVK_F15;
  if (k == "f16") return (CGKeyCode)kVK_F16;
  if (k == "f17") return (CGKeyCode)kVK_F17;
  if (k == "f18") return (CGKeyCode)kVK_F18;
  if (k == "f19") return (CGKeyCode)kVK_F19;
  if (k == "f20") return (CGKeyCode)kVK_F20;
  if (k == "capslock") return (CGKeyCode)kVK_CapsLock;
  if (k == "minus") return (CGKeyCode)kVK_ANSI_Minus;
  if (k == "equal") return (CGKeyCode)kVK_ANSI_Equal;
  if (k == "comma") return (CGKeyCode)kVK_ANSI_Comma;
  if (k == "period") return (CGKeyCode)kVK_ANSI_Period;
  if (k == "slash") return (CGKeyCode)kVK_ANSI_Slash;
  if (k == "backslash") return (CGKeyCode)kVK_ANSI_Backslash;
  if (k == "grave") return (CGKeyCode)kVK_ANSI_Grave;
  if (k == "semicolon") return (CGKeyCode)kVK_ANSI_Semicolon;
  if (k == "quote" || k == "apostrophe") return (CGKeyCode)kVK_ANSI_Quote;
  if (k == "leftbracket") return (CGKeyCode)kVK_ANSI_LeftBracket;
  if (k == "rightbracket") return (CGKeyCode)kVK_ANSI_RightBracket;
  if (k == "numpad0") return (CGKeyCode)kVK_ANSI_Keypad0;
  if (k == "numpad1") return (CGKeyCode)kVK_ANSI_Keypad1;
  if (k == "numpad2") return (CGKeyCode)kVK_ANSI_Keypad2;
  if (k == "numpad3") return (CGKeyCode)kVK_ANSI_Keypad3;
  if (k == "numpad4") return (CGKeyCode)kVK_ANSI_Keypad4;
  if (k == "numpad5") return (CGKeyCode)kVK_ANSI_Keypad5;
  if (k == "numpad6") return (CGKeyCode)kVK_ANSI_Keypad6;
  if (k == "numpad7") return (CGKeyCode)kVK_ANSI_Keypad7;
  if (k == "numpad8") return (CGKeyCode)kVK_ANSI_Keypad8;
  if (k == "numpad9") return (CGKeyCode)kVK_ANSI_Keypad9;
  if (k == "numpaddivide") return (CGKeyCode)kVK_ANSI_KeypadDivide;
  if (k == "numpadenter") return (CGKeyCode)kVK_ANSI_KeypadEnter;
  if (k == "numpadminus") return (CGKeyCode)kVK_ANSI_KeypadMinus;
  if (k == "numpadmultiply") return (CGKeyCode)kVK_ANSI_KeypadMultiply;
  if (k == "numpadplus") return (CGKeyCode)kVK_ANSI_KeypadPlus;
  if (k == "numpaddecimal") return (CGKeyCode)kVK_ANSI_KeypadDecimal;
  if (k == "numpadequal" || k == "numpadequals") return (CGKeyCode)kVK_ANSI_KeypadEquals;

  return (CGKeyCode)0xFFFF;
}
#endif

#if defined(Q_OS_WIN)
namespace {
enum WinMod { ModShift = 1, ModControl = 2, ModAlt = 4 };

struct WinKey {
  WORD vk;
  WORD mods;
};

// Ask the active Windows keyboard layout for a character's virtual key and
// the modifiers needed to type it (e.g. '+' is Shift+VK_OEM_PLUS).
static WinKey winKeyFromChar(char c)
{
  WinKey key = { 0, 0 };
  SHORT scan = VkKeyScanA(c);
  if (scan == -1) return key;
  key.vk = LOBYTE(scan);
  WORD shiftState = HIBYTE(scan);
  if (shiftState & 1) key.mods |= ModShift;
  if (shiftState & 2) key.mods |= ModControl;
  if (shiftState & 4) key.mods |= ModAlt;
  return key;
}

// Translate a Renoise/X11-style key name into a Windows virtual key.
static WinKey winVirtualKey(const QString &name)
{
  const QString k = name.trimmed().toLower();

  static const struct { const char *name; WORD vk; } named[] = {
    { "backspace", VK_BACK }, { "bksp", VK_BACK }, { "bs", VK_BACK },
    { "tab", VK_TAB }, { "enter", VK_RETURN }, { "return", VK_RETURN },
    { "esc", VK_ESCAPE }, { "escape", VK_ESCAPE }, { "space", VK_SPACE },
    { "insert", VK_INSERT }, { "ins", VK_INSERT },
    { "delete", VK_DELETE }, { "del", VK_DELETE },
    { "home", VK_HOME }, { "end", VK_END },
    { "pgup", VK_PRIOR }, { "prior", VK_PRIOR }, { "pageup", VK_PRIOR },
    { "pgdn", VK_NEXT }, { "next", VK_NEXT }, { "pagedown", VK_NEXT },
    { "up", VK_UP }, { "down", VK_DOWN }, { "left", VK_LEFT }, { "right", VK_RIGHT },
    { "capslock", VK_CAPITAL }, { "numlock", VK_NUMLOCK },
    { "scroll", VK_SCROLL }, { "scrolllock", VK_SCROLL },
    { "print", VK_PRINT }, { "prtsc", VK_PRINT }, { "snapshot", VK_SNAPSHOT },
    { "pause", VK_PAUSE }, { "break", VK_CANCEL }, { "apps", VK_APPS },
    { "shift", VK_SHIFT }, { "lshift", VK_LSHIFT }, { "rshift", VK_RSHIFT },
    { "ctrl", VK_CONTROL }, { "control", VK_CONTROL },
    { "lctrl", VK_LCONTROL }, { "lcontrol", VK_LCONTROL },
    { "rctrl", VK_RCONTROL }, { "rcontrol", VK_RCONTROL },
    { "alt", VK_MENU }, { "lalt", VK_LMENU }, { "ralt", VK_RMENU },
    { "win", VK_LWIN }, { "lwin", VK_LWIN }, { "rwin", VK_RWIN },
    { "numpad0", VK_NUMPAD0 }, { "numpad1", VK_NUMPAD1 },
    { "numpad2", VK_NUMPAD2 }, { "numpad3", VK_NUMPAD3 },
    { "numpad4", VK_NUMPAD4 }, { "numpad5", VK_NUMPAD5 },
    { "numpad6", VK_NUMPAD6 }, { "numpad7", VK_NUMPAD7 },
    { "numpad8", VK_NUMPAD8 }, { "numpad9", VK_NUMPAD9 },
    { "numpadadd", VK_ADD }, { "numpadplus", VK_ADD },
    { "numpadsubtract", VK_SUBTRACT }, { "numpadminus", VK_SUBTRACT },
    { "numpadmul", VK_MULTIPLY }, { "numpadmultiply", VK_MULTIPLY },
    { "numpaddivide", VK_DIVIDE }, { "numpaddecimal", VK_DECIMAL },
    { "numpadenter", VK_RETURN }, { "numpadequal", VK_ADD }
  };
  for (size_t i = 0; i < sizeof(named) / sizeof(named[0]); ++i) {
    if (k == QLatin1String(named[i].name)) {
      WinKey key = { named[i].vk, 0 };
      return key;
    }
  }

  if (k.length() > 1 && k.at(0) == QLatin1Char('f')) {
    bool ok = false;
    int n = k.mid(1).toInt(&ok);
    if (ok && n >= 1 && n <= 24) {
      WinKey key = { (WORD)(VK_F1 + n - 1), 0 };
      return key;
    }
  }

  if (k == QLatin1String("plus")) return winKeyFromChar('+');
  if (k == QLatin1String("minus")) return winKeyFromChar('-');
  if (k == QLatin1String("comma")) return winKeyFromChar(',');
  if (k == QLatin1String("period")) return winKeyFromChar('.');
  if (k == QLatin1String("slash")) return winKeyFromChar('/');
  if (k == QLatin1String("backslash")) return winKeyFromChar('\\');
  if (k == QLatin1String("grave")) return winKeyFromChar('`');
  if (k == QLatin1String("equal")) return winKeyFromChar('=');
  if (k == QLatin1String("bracketleft")) return winKeyFromChar('[');
  if (k == QLatin1String("bracketright")) return winKeyFromChar(']');
  if (k == QLatin1String("semicolon")) return winKeyFromChar(';');
  if (k == QLatin1String("quote") || k == QLatin1String("apostrophe"))
    return winKeyFromChar('\'');
  if (k.length() == 1) return winKeyFromChar(k.at(0).toLatin1());

  WinKey none = { 0, 0 };
  return none;
}

static void sendWinModifiers(CSendKeys *sendKeys, WORD mods, bool down)
{
  const BYTE vk[] = { VK_SHIFT, VK_CONTROL, VK_MENU };
  const WORD flag[] = { ModShift, ModControl, ModAlt };
  for (int i = 0; i < 3; ++i) {
    int idx = down ? i : 2 - i;
    if (mods & flag[idx]) {
      if (down) sendKeys->SendVirtualKeyDown(vk[idx]);
      else sendKeys->SendVirtualKeyUp(vk[idx]);
    }
  }
}
} // namespace
#endif

void X11DoTool::sendKey(QString sequence, bool onoff) {

  if (sequence.size() == 0) {
    return;
  }

  // Qt5/Qt6-compatible split (Qt::SkipEmptyParts needs Qt >= 5.14)
#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
  QStringList l = sequence.split("+", Qt::SkipEmptyParts);
#else
  QStringList l = sequence.split("+", QString::SkipEmptyParts);
#endif
  for (int i = 0; i < l.size(); ++i) {
    l[i] = l[i].trimmed();
  }

#if defined(Q_OS_MAC)
  QList<CGKeyCode> keys;
  CGEventFlags flags = 0;

  for (int i = 0; i < l.size(); ++i) {
    QString tok = l.at(i).trimmed();
    if (tok.isEmpty()) continue;
    if (symbolmap.contains(tok)) {
      tok = symbolmap.value(tok);
    }

    CGEventFlags modFlag = 0;
    CGKeyCode modCode = 0;
    if (isMacModifier(tok, modFlag, modCode)) {
      flags = (CGEventFlags)(flags | modFlag);
      keys.append(modCode);
      continue;
    }

    CGKeyCode code = macKeyCodeForKey(tok);
    if (code == (CGKeyCode)0xFFFF) {
      qDebug() << "No such key '" << tok << "'. Ignoring it.";
      continue;
    }
    keys.append(code);
  }

  if (keys.isEmpty()) return;

  CGEventSourceRef source = CGEventSourceCreate(kCGEventSourceStateHIDSystemState);

  if (onoff) {
    for (int i = 0; i < keys.size(); ++i) {
      CGEventRef ev = CGEventCreateKeyboardEvent(source, keys[i], true);
      CGEventSetFlags(ev, flags);
      CGEventPost(kCGHIDEventTap, ev);
      CFRelease(ev);
    }
  } else {
    for (int i = keys.size() - 1; i >= 0; --i) {
      CGEventRef ev = CGEventCreateKeyboardEvent(source, keys[i], false);
      CGEventSetFlags(ev, flags);
      CGEventPost(kCGHIDEventTap, ev);
      CFRelease(ev);
    }
  }

  CFRelease(source);

#elif defined(Q_OS_WIN)
  // Send real key down / key up events so that MIDI controller buttons
  // behave the same way as on the X11 and macOS platforms.
  QList<WinKey> keys;
  for (int i = 0; i < l.size(); ++i) {
    QString tok = l.at(i).trimmed();
    if (tok.isEmpty()) continue;
    if (symbolmap.contains(tok)) tok = symbolmap.value(tok);

    WinKey key = winVirtualKey(tok);
    if (key.vk == 0) {
      qDebug() << "No such key '" << tok << "'. Ignoring it.";
      continue;
    }
    keys.append(key);
  }

  if (keys.isEmpty() || sendKeys == NULL) return;

  if (onoff) {
    for (int i = 0; i < keys.size(); ++i) {
      sendWinModifiers(sendKeys, keys[i].mods, true);
      sendKeys->SendVirtualKeyDown(keys[i].vk);
    }
  } else {
    for (int i = keys.size() - 1; i >= 0; --i) {
      sendKeys->SendVirtualKeyUp(keys[i].vk);
      sendWinModifiers(sendKeys, keys[i].mods, false);
    }
  }

#elif defined(Q_WS_X11) /* Qt4 */ || defined(Q_OS_LINUX) /* Qt5/Qt6 */
  switch (backend) {
    case X11Backend:
      sendKeyX11(l, onoff);
      break;
    case UinputBackend:
      sendKeyUinput(l, onoff);
      break;
    case NoBackend:
      break;
  }
#else
  Q_UNUSED(onoff);
  qDebug() << "sendKey not implemented for this platform:" << sequence;
#endif
}
