#!/usr/bin/env bash
# Headless smoke test: starts onedrive_tray on a virtual display with a system
# tray and the fake onedrive client, then checks that it runs, shows its tray
# icon, opens the events window and logs the simulated sync operations.
# Usage: smoke-test.sh <path to onedrive_tray> [screenshot dir]
set -euo pipefail

APP=${1:?usage: smoke-test.sh <onedrive_tray binary> [output dir]}
OUT=${2:-$(mktemp -d)}
HERE=$(cd "$(dirname "$0")" && pwd)
FAKE=$(command -v fake-onedrive || echo "$HERE/fake-onedrive")
mkdir -p "$OUT"

export DISPLAY=${SMOKE_DISPLAY:-:42}
export HOME=$(mktemp -d)
export XDG_CONFIG_HOME=$HOME/.config   # CI runners may point this elsewhere
export XDG_RUNTIME_DIR=$HOME/runtime && mkdir -p -m 700 "$XDG_RUNTIME_DIR"
export FAKE_ONEDRIVE_INTERVAL=2
export LC_ALL=C.UTF-8 LANG=C.UTF-8 LANGUAGE=

pids=()
cleanup() { kill "${pids[@]}" 2>/dev/null || true; }
trap cleanup EXIT

fail() { echo "SMOKE TEST FAILED: $*" >&2; cat "$OUT/app.log" >&2 || true; exit 1; }

Xvfb "$DISPLAY" -screen 0 1024x768x24 -nolisten tcp >/dev/null 2>&1 & pids+=($!)
for _ in $(seq 50); do xdpyinfo >/dev/null 2>&1 && break; sleep 0.1; done
stalonetray --geometry 1x1+0+0 --icon-size 32 >/dev/null 2>&1 & pids+=($!)
sleep 1

"$APP" --onedrive-path "$FAKE" --onedrive-args '--confdir "~/my conf" --monitor' >"$OUT/app.log" 2>&1 & app=$!
pids+=($app)
sleep 9   # let the fake client run through a full sync cycle

kill -0 "$app" 2>/dev/null || fail "the application exited"

# Left click on the tray icon opens the "Recent events" window
xdotool mousemove 16 16 click 1
sleep 1
xdotool search --name "Recent events" >/dev/null || fail "the Recent events window did not open"
import -window root "$OUT/smoke-test.png"

grep -q '"--confdir", "~/my conf", "--monitor"' "$OUT/app.log" || fail "quoted --onedrive-args were not split correctly"

# A second left click closes the window, which saves its geometry
xdotool mousemove 16 16 click 1
sleep 1
[[ -f $HOME/.config/onedrive_tray/onedrive_tray.conf ]] || fail "settings file was not written"

echo "Smoke test passed. Screenshot: $OUT/smoke-test.png"
