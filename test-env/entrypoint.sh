#!/usr/bin/env bash
# Builds onedrive_tray from /src and runs it on a virtual desktop.
#
# Commands:
#   desktop     (default) desktop with a system tray, viewable at http://localhost:6080
#   build       only configure, build and run the unit tests
#   smoke-test  headless check that the app starts and parses onedrive output
#   shell       interactive shell (e.g. to run "onedrive" once to log in)
#
# Environment:
#   QT_VERSION     5 or 6 (default 6)
#   ONEDRIVE_MODE  fake (simulated client, default) or real (abraunegg onedrive)
#   ONEDRIVE_ARGS  arguments passed to onedrive (default: the app's own default)
#   APP_LANG       locale for the app, e.g. pt_BR.UTF-8 or fr_FR.UTF-8
set -euo pipefail

SRC=${SRC:-/src}
BUILD_DIR=/build/qt${QT_VERSION}
APP=$BUILD_DIR/onedrive_tray

log() { printf '\033[1;34m[test-env]\033[0m %s\n' "$*"; }

build() {
    if [[ ! -f $SRC/CMakeLists.txt ]]; then
        echo "The source tree is not mounted at $SRC" >&2
        exit 1
    fi
    log "Building with Qt ${QT_VERSION} in ${BUILD_DIR}"
    cmake -S "$SRC" -B "$BUILD_DIR" -G Ninja -DONEDRIVE_TRAY_QT_MAJOR="${QT_VERSION}" -DCMAKE_BUILD_TYPE=Debug
    cmake --build "$BUILD_DIR"
    log "Running unit tests"
    ctest --test-dir "$BUILD_DIR" --output-on-failure
}

start_display() {
    export XDG_RUNTIME_DIR=/tmp/runtime-$UID
    mkdir -p -m 700 "$XDG_RUNTIME_DIR"
    rm -f /tmp/.X1-lock /tmp/.X11-unix/X1
    Xvfb "$DISPLAY" -screen 0 "${SCREEN:-1280x800x24}" -nolisten tcp &
    for _ in $(seq 50); do xdpyinfo >/dev/null 2>&1 && break; sleep 0.1; done
    eval "$(dbus-launch --sh-syntax)"
    openbox &
    # A visible system tray in the top-right corner
    stalonetray --geometry 1x1-0+0 --icon-size 32 --grow-gravity E --background '#2d2d2d' \
        --kludges force_icons_size --window-strut top >/dev/null 2>&1 &
    sleep 1
}

onedrive_options() {
    APP_ARGS=()
    case "$ONEDRIVE_MODE" in
        fake) APP_ARGS+=(--onedrive-path /usr/local/bin/fake-onedrive) ;;
        real) APP_ARGS+=(--onedrive-path "$(command -v onedrive)") ;;
        *) echo "ONEDRIVE_MODE must be 'fake' or 'real'" >&2; exit 1 ;;
    esac
    if [[ -n $ONEDRIVE_ARGS ]]; then
        APP_ARGS+=(--onedrive-args "$ONEDRIVE_ARGS")
    fi
    if [[ $ONEDRIVE_MODE == real && ! -f $HOME/.config/onedrive/refresh_token ]]; then
        log "WARNING: onedrive is not logged in yet. See test-env/README.md (\"Real OneDrive\")."
    fi
}

run_app_loop() {
    # Restart the app if it exits (e.g. "Quit" from the tray menu) so the
    # desktop stays usable. Close the container to stop.
    while true; do
        log "Starting onedrive_tray (Qt ${QT_VERSION}, ${ONEDRIVE_MODE} onedrive)"
        if [[ -n $APP_LANG ]]; then
            LANG=$APP_LANG LC_ALL=$APP_LANG LANGUAGE= "$APP" "${APP_ARGS[@]}" || true
        else
            "$APP" "${APP_ARGS[@]}" || true
        fi
        log "onedrive_tray exited; restarting in 3 s (right-click the desktop to open a terminal)"
        sleep 3
    done
}

cmd=${1:-desktop}
case "$cmd" in
    build)
        build
        ;;
    smoke-test)
        build
        exec smoke-test.sh "$APP"
        ;;
    shell)
        exec bash
        ;;
    desktop)
        build
        start_display
        x11vnc -display "$DISPLAY" -forever -shared -nopw -quiet -rfbport 5900 >/dev/null 2>&1 &
        websockify --web /usr/share/novnc 6080 localhost:5900 >/dev/null 2>&1 &
        xterm -geometry 100x20+20+500 -title "test-env terminal" &
        onedrive_options
        log "Desktop ready: open http://localhost:6080/vnc.html?autoconnect=1&resize=scale"
        run_app_loop
        ;;
    *)
        exec "$@"
        ;;
esac
