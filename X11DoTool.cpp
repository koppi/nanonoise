#include <QDebug>
#include <QStringList>

#include "X11DoTool.h"

#if defined(Q_OS_MAC)
#include <ApplicationServices/ApplicationServices.h>
#include <Carbon/Carbon.h> // for kVK_* constants
#elif defined(Q_OS_WIN)
#include <windows.h>
#elif defined(Q_WS_X11) /* Qt4 */ || defined(Q_OS_LINUX) /* Qt5 */
  #include <X11/extensions/XTest.h>
  #include <X11/keysymdef.h>
#endif

X11DoTool::X11DoTool(QWidget *parent)
{
  m_parent = parent;

#if defined(Q_OS_MAC)
  // No global setup required for CGEvent-based key posting.
#elif defined(Q_OS_WIN)
  sendKeys = new CSendKeys();
#elif defined(Q_WS_X11) /* Qt4 */ || defined(Q_OS_LINUX) /* Qt5 */

  if (qgetenv("XDG_SESSION_TYPE") == QString("wayland")) {
    qDebug() << "Error: wayland not supported yet\n";
    exit(1);
  }

  dpy = QX11Info::display();

  int dummy;
  if (!XTestQueryExtension(dpy, &dummy, &dummy, &dummy, &dummy)) {
    qDebug() << "Error: No XTEST extension available on screen"
             << QX11Info::appScreen() << "\n";
    exit(1);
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
  symbolmap.insert("Apps", "{APPS}");

  symbolmap.insert("Alt", "%");
  symbolmap.insert("RAlt", "%");
  symbolmap.insert("Ctrl", "^");
  symbolmap.insert("Shift", "+");
  symbolmap.insert("RShift", "+");
  symbolmap.insert("Space", " ");
  symbolmap.insert("NumpadEqual", "=");
  symbolmap.insert("Numpad0", "{Numpad0}");
  symbolmap.insert("Numpad1", "{Numpad1}");
  symbolmap.insert("Numpad2", "{Numpad2}");
  symbolmap.insert("Numpad3", "{Numpad3}");
  symbolmap.insert("Numpad4", "{Numpad4}");
  symbolmap.insert("Numpad5", "{Numpad5}");
  symbolmap.insert("Numpad6", "{Numpad6}");
  symbolmap.insert("Numpad7", "{Numpad7}");
  symbolmap.insert("Numpad8", "{Numpad8}");
  symbolmap.insert("Numpad9", "{Numpad9}");
  symbolmap.insert("NumpadDivide", "/");
  symbolmap.insert("NumpadEnter", "~");

  symbolmap.insert("NumpadMinus", "-");
  symbolmap.insert("NumpadMultiply", "*");
  symbolmap.insert("NumpadPlus", "{PLUS}");
  symbolmap.insert("Comma", ",");
  symbolmap.insert("Capital", "{CAPSLOCK}");
  symbolmap.insert("Minus", "{SUBTRACT}");
  symbolmap.insert("Plus", "{PLUS}");

  symbolmap.insert("Backslash", "\\");
//TODO  symbolmap.insert("Grave", "grave");

//TODO  symbolmap.insert("Scroll", "Scroll_Lock");

  // TODO add more mappings here and test the rest
  symbolmap.insert("control", "^");
  symbolmap.insert("meta", "%");
  symbolmap.insert("super", "%");
#endif
}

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

void X11DoTool::sendKey(QString sequence, bool onoff) {

  if (sequence.size() == 0) {
    return;
  }

  // Qt5/Qt6-compatible split
  QStringList l = sequence.split("+", Qt::SkipEmptyParts);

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
  // Keep existing Windows behavior (best-effort; not the focus of this task).
  QString winSeq;
  for (int i = 0; i < l.size(); ++i) {
    QString tok = l.at(i);
    if (symbolmap.contains(tok)) tok = symbolmap.value(tok);
    winSeq += tok;
  }
  if (sendKeys) {
    QByteArray ba = winSeq.toLocal8Bit();
    sendKeys->SendKeys(ba.data(), false);
  }

#elif defined(Q_WS_X11) /* Qt4 */ || defined(Q_OS_LINUX) /* Qt5 */
  int *keys = NULL;
  int nkeys = 0;
  int keys_len = 10;

  keys = (int*)malloc(keys_len * sizeof(int));
  int keysym;

  for (int i = 0; i < l.size(); ++i) {
    QString tok = l.at(i);

    // Check if tok is an alias to another key
    if (symbolmap.contains(tok)) {
      tok = symbolmap.value(tok);
    }

    keysym = XStringToKeysym(tok.toLocal8Bit().data());
    if (keysym == NoSymbol) {
      qDebug() << "(symbol) No such key name '" << tok << "'. Ignoring it.";
      continue;
    }

    keys[nkeys] = XKeysymToKeycode(dpy, keysym);

    if (keys[nkeys] == 0) {
      qDebug() << "No such key '" << tok << "'. Ignoring it.";
      continue;
    }

    nkeys++;
    if (nkeys == keys_len) {
      keys_len *= 2;
      keys = (int *)realloc(keys, keys_len);
    }
  }

  if (onoff) {
    for (int i = 0; i < nkeys; i++) {
      XTestFakeKeyEvent(dpy, keys[i], True, CurrentTime);
    }
  }

  if (!onoff) {
    for (int i = nkeys - 1; i >= 0; i--) {
      XTestFakeKeyEvent(dpy, keys[i], False, CurrentTime);
    }
  }

  free(keys);
  XFlush(dpy);
#else
  Q_UNUSED(onoff);
  qDebug() << "sendKey not implemented for this platform:" << sequence;
#endif
}
