# onedrive_tray

A small system tray application that runs and monitors the
[OneDrive client developed by abraunegg](https://github.com/abraunegg/onedrive).

- **Left click** on the icon shows the *Recent events* window with the synchronization progress.
- **Right click** opens a menu with the available options (free space, open the OneDrive folder,
  suspend/restart the synchronization, icon color, ...).
- **Middle click** shows the PID of the onedrive client.

The application is written in C++17 with Qt. It builds with **Qt 6** (preferred) or **Qt 5.15**.

To use it you must first install the onedrive client from https://github.com/abraunegg/onedrive.

## Building

### Dependencies

Debian / Ubuntu, Qt 6:

```
sudo apt install cmake g++ qt6-base-dev qt6-svg-dev qt6-tools-dev qt6-tools-dev-tools qt6-l10n-tools libgl-dev
```

Debian / Ubuntu, Qt 5:

```
sudo apt install cmake g++ qtbase5-dev libqt5svg5-dev qttools5-dev qttools5-dev-tools
```

Fedora (Qt 6): `sudo dnf install cmake gcc-c++ qt6-qtbase-devel qt6-qtsvg-devel qt6-qttools-devel`

Arch Linux (Qt 6): `sudo pacman -S cmake qt6-base qt6-svg qt6-tools`

### Compile

```
git clone https://github.com/DanielBorgesOliveira/onedrive_tray.git
cd onedrive_tray
cmake -S . -B build
cmake --build build
```

This creates the `build/onedrive_tray` binary. Qt 6 is used when it is available; to force a
version pass `-DONEDRIVE_TRAY_QT_MAJOR=5` (or `6`) to the first `cmake` command.

Run the unit tests with `ctest --test-dir build`.

To try the app in a ready-made Linux desktop (Docker, also works on Windows and macOS), see
[test-env/README.md](test-env/README.md).

### Install

```
sudo cmake --install build
```

By default this installs `/usr/local/bin/onedrive_tray` and the systemd user unit
`/usr/local/lib/systemd/user/onedrive_tray.service`. Use `-DCMAKE_INSTALL_PREFIX=/usr` to install
under `/usr`, and `-DSYSTEMD_USER_UNIT_DIR=...` to put the unit somewhere else.

Translations are compiled into the binary, so there are no `.qm` files to copy.

## Running

```
onedrive_tray --onedrive-path [path to onedrive client] --onedrive-args "[onedrive client arguments]"
```

Options:

| Option | Description |
| --- | --- |
| `-p`, `--onedrive-path <path>` | Path to the onedrive program (default: `onedrive` from `PATH`) |
| `-a`, `--onedrive-args <args>` | Arguments passed to onedrive (default: `--verbose --monitor`). Quotes are respected, e.g. `--onedrive-args '--confdir "~/My Config" --monitor'` |
| `-s`, `--silent-fail` | Do not show an error dialog when no system tray is available |

To start it automatically when you log in, enable the systemd user service:

```
systemctl --user enable --now onedrive_tray.service
```

The settings (icon color, window size and position) are stored in
`~/.config/onedrive_tray/onedrive_tray.conf`.

## Project layout

```
CMakeLists.txt          build definition
src/                    application sources:
  trayapp.*             tray icon, menu, and the glue between the parts
  onedriveprocess.*     runs the onedrive client and parses its output (no GUI code)
  outputparser.*        turns one line of onedrive output into an event (no GUI code)
  eventlogwindow.*      the "Recent events" window
  settings.*            loading and saving the settings
tests/                  unit tests (Qt Test)
resources/              icons and the Qt resource file
translations/           Qt Linguist .ts files
dist/                   systemd user unit template
test-env/               Docker test environment (desktop in the browser, fake onedrive)
```

## Translations

The translations are the `translations/onedrive_tray_xx.ts` files. To add a language:

1. Copy an existing file to `translations/onedrive_tray_xx.ts` (where `xx` is the language code) and
   change the `language` attribute at the top, or create it with `lupdate src -ts translations/onedrive_tray_xx.ts`.
2. Re-run `cmake -S . -B build` so the new file is picked up.
3. Refresh the file with the current source strings. With Qt 6: `cmake --build build --target update_translations`.
   With Qt 5: `lupdate src -ts translations/onedrive_tray_xx.ts`.
4. Translate it with `linguist translations/onedrive_tray_xx.ts`. Mark each entry as done
   (Ctrl+Enter): entries left "unfinished" are not shown in the application.
5. Rebuild. The translation is compiled and embedded automatically.

To test a translation without rebuilding, put a compiled `onedrive_tray_xx.qm` next to the binary;
it takes precedence over the embedded one.

The application parses the console output of the onedrive client v2.5 (and the older v2.4).
If a client update changes its messages, update `src/outputparser.cpp`, its tests in
`tests/tst_outputparser.cpp` and the fake client in `test-env/fake-onedrive`.

See the [Qt Linguist manual](https://doc.qt.io/qt-6/qtlinguist-index.html) for more.

## Proxy settings

- When running the program directly from a shell, set the `HTTP_PROXY` and `HTTPS_PROXY`
  environment variables; the onedrive subprocess inherits them.
- When using the systemd service, run `systemctl --user edit onedrive_tray.service` and add
  (replacing `ip.address:port` with your proxy):

  ```
  [Service]
  Environment="HTTP_PROXY=http://ip.address:port"
  Environment="HTTPS_PROXY=http://ip.address:port"
  ```

- Reference: [onedrive documentation](https://github.com/abraunegg/onedrive/blob/master/docs/USAGE.md#access-onedrive-service-through-a-proxy).

## Pre-compiled binaries

- AUR package for Arch Linux maintained by [jugendhacker](https://github.com/jugendhacker):
  https://aur.archlinux.org/packages/onedrive_tray-git/
