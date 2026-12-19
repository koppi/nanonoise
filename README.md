# nanonoise - map midi to Renoise keystrokes

The nanonoise application is a quick hack to enable sending keystrokes to
the [Renoise tracking software](https://www.renoise.com/) triggered by midi cc messages and midi mmc
commands.

The app was originally written for the KORG nanoKONTROL midi controller,
however it should also work with other midi controller hardware. The source
code builds with Qt 5 or Qt 6 and runs under Linux (X11 and Wayland) and macOS.

![nanonoise-midi-mapping-mode](https://github.com/koppi/nanonoise/raw/gh-pages/nanonoise-midi-mapping-mode.png "midi mapping mode")

![nanonoise-assign-renoise-action](https://github.com/koppi/nanonoise/raw/gh-pages/nanonoise-assign-renoise-action.png "assign Renoise keystroke")

## Features

* Maps midi cc messages and midi mmc commands to Renoise keystrokes
 - Sends a key press event triggered by a midi cc message with the value 127.
 - Sends a key release event triggered by a midi cc message with the value 0.
 - Sends a key press- and release event triggered by a midi mmc command.
 - Parses your most recent ~/.renoise/V??????/KeyBindings.xml to get the
   knowledge about Renoise keystroke actions.
 - Works on X11 (via XTEST) and on Wayland (via a virtual uinput keyboard);
   the backend is selected automatically from the session type.

* Virtual midi output port
 - Forwards only midi cc messages which are not mapped to trigger keystrokes.
   Select this virtual midi output port as a Renoise midi input port. In this
   way you can still map non-keystroke-triggering buttons, sliders and knobs
   in Renoise.

* Virtual midi input port
 - Recives midi messages of other midi gear connected to this port. In this
   way you can attach additional midi controller hardware to the application.

* Support for midi controller hardware:
 - nanoKONTROL - Scene switch support. Scene switch is triggered by the
   nanoKONTROL's scene switch sysex message.
 - Support for additional midi controller hardware can be added to the
   source code. Send your patches, please.
   
## Install and compile nanonoise from source code

### Linux (Ubuntu / Debian)

First install the development packages needed to build nanonoise. With Qt 5:

```bash
sudo apt -y install qtbase5-dev libasound2-dev libx11-dev libxtst-dev
```

Or, to build against Qt 6:

```bash
sudo apt -y install qt6-base-dev libasound2-dev libx11-dev libxtst-dev
```

nanonoise detects the session type at startup. On X11, keystrokes are sent
through XTEST. On Wayland, a virtual keyboard is created via `/dev/uinput`, so
the user running nanonoise needs access to that device. On Debian/Ubuntu this
is usually granted by adding the user to the `input` group (log out and back in
afterwards):

```bash
sudo usermod -aG input $USER
```

Then download the application's source code from the github.com repository:

```bash
git clone git://github.com/koppi/nanonoise.git
```

(this will create the directory nanonoise/) and compile nanonoise:

```bash
cd nanonoise
qmake          # use qmake6 instead to build with Qt 6
make -j$(nproc)
```

Install and run nanonoise as follows:

```bash
sudo cp nanonoise /usr/local/bin
nanonoise &
```

### macOS

Install Qt 5 (Homebrew example):

```bash
brew install qt@5
```

Clone and build:

```bash
git clone git://github.com/koppi/nanonoise.git
cd nanonoise
/opt/homebrew/opt/qt@5/bin/qmake nanonoise.pro
make -j$(sysctl -n hw.ncpu)
```

Run the app:

```bash
open nanonoise.app
```

Notes:
- On macOS, nanonoise uses CoreMIDI for MIDI input/output and posts synthetic key events to control Renoise.
- You may need to grant Accessibility (and possibly Input Monitoring) permission in System Settings so nanonoise can send keystrokes to Renoise.
- The MIDI input port list is refreshed when opening the "MIDI in port" menu.

### Windows (MSYS2 / MinGW)

Install the compiler and Qt 5 in an MSYS2 UCRT64 shell:

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-qt5
```

Then build and run:

```bash
cd ~/nanonoise
qmake-qt5 nanonoise.pro
make -j$(nproc)
./release/nanonoise.exe
```

Qt 6 works as well: install `mingw-w64-ucrt-x86_64-qt6-base` and run `qmake`
instead of `qmake-qt5` (when both versions are installed, `qmake` selects Qt 6
and `qmake-qt5` selects Qt 5). The same commands work in an MSYS2 MINGW64
shell with the `mingw-w64-x86_64-*` packages.

Windows builds use the Windows Multimedia (WinMM) MIDI API. WinMM does not
provide virtual MIDI ports, so the "filtered" MIDI output port available on
Linux/macOS is not available on Windows. Synthetic keystrokes are sent to the
foreground window, so Renoise must be focused for the mapped actions to work.

## Supported operating systems

- [x] Linux - Ubuntu 22.04 - 26.04 LTS (X11 and Wayland, Qt 5 or Qt 6).
- [x] macOS - builds with Qt 5 (Homebrew) and CoreMIDI (tested on Apple Silicon).
- [x] Windows - builds with MSYS2/MinGW and Qt 5 or Qt 6, using WinMM MIDI and native key events.

# Contact

* Renoise forum support thread: > Nanonoise - Midi Control Renoise Tool
  https://forum.renoise.com/t/nanonoise-midi-control-renoise-tool-for-linux/23704

## Thanks

* to the Renoise developers for porting Renoise to Linux.
  see http://www.renoise.com/

* to Jordan Sissel for his code to send keystrokes using X11's XTEST extension
  see http://www.semicomplete.com/projects/xdotool/

* to Rui Nuno Capela for his qtractor source code
  see http://qtractor.sourceforge.net/

* to github.com for filespace and backup
  see http://github.com/
