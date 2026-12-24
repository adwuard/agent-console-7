#!/usr/bin/env bash
# Deploys the cross-built binary to the Raspberry Pi and (re)starts it in the
# running desktop session. Usage: tools/pi_cross/deploy.sh [--no-run]
#
# Expects PI_HOST, PI_USER, PI_PASS (password auth via sshpass is required for
# unattended runs; otherwise plain ssh/scp will prompt).
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
PROJ="$(cd "$HERE/../.." && pwd)"
APP="$PROJ/source/embedded"
SDK="${TUYAOPEN_SDK:-$PROJ/../../TuyaOpenSDK}"
MODELS="$SDK/platform/LINUX/tuyaos_adapter/src/driver/tkl_audio/models"
PI_HOST="${PI_HOST:-192.168.88.127}"
PI_USER="${PI_USER:-tuya}"
REMOTE_DIR="${REMOTE_DIR:-/home/tuya/ces_agent}"
BIN_NAME="${BIN_NAME:-app_QIO_0.1.0.bin}"

BIN="$(ls "$APP"/dist/*/"$BIN_NAME" 2>/dev/null | head -1 || true)"
[ -n "$BIN" ] || { echo "binary $BIN_NAME not found under $APP/dist" >&2; exit 1; }

SSH=(ssh -o LogLevel=ERROR)
SCP=(scp -o LogLevel=ERROR)
if command -v sshpass >/dev/null 2>&1 && [ -n "${PI_PASS:-}" ]; then
    SSH=(sshpass -p "$PI_PASS" "${SSH[@]}")
    SCP=(sshpass -p "$PI_PASS" "${SCP[@]}")
fi

# The Pi SDK initializes the keyword engine even for push-to-talk. Missing
# assets can terminate the process immediately after ALSA successfully opens.
TARGET="$PI_USER@$PI_HOST"
"${SSH[@]}" "$TARGET" "mkdir -p '$REMOTE_DIR' ~/tuyaopen_models"
for name in mdtc_chunk_300ms.mnn tokens.txt; do
    if ! "${SSH[@]}" "$TARGET" "test -s ~/tuyaopen_models/$name"; then
        [ -s "$MODELS/$name" ] || { echo "Missing $name in $MODELS. Set TUYAOPEN_SDK." >&2; exit 1; }
        "${SCP[@]}" "$MODELS/$name" "$TARGET:tuyaopen_models/$name.partial"
        "${SSH[@]}" "$TARGET" "mv ~/tuyaopen_models/$name.partial ~/tuyaopen_models/$name"
    fi
done
"${SCP[@]}" "$HERE/ces_runtime.sh" "$HERE/ces-alsa.conf" "$PI_USER@$PI_HOST:$REMOTE_DIR/"
sha=$(shasum -a 256 "$BIN" | awk '{print $1}')
"${SCP[@]}" "$BIN" "$TARGET:$REMOTE_DIR/$BIN_NAME.partial"
"${SSH[@]}" "$TARGET" "cd '$REMOTE_DIR' && echo '$sha  $BIN_NAME.partial' | sha256sum -c - && chmod +x '$BIN_NAME.partial' && mv '$BIN_NAME.partial' '$BIN_NAME'"

[ "${1:-}" = "--no-run" ] && exit 0

# pkill/pgrep -f would match this very ssh command line; bracket the extension.
KILL_PAT="${BIN_NAME%.*}[.]${BIN_NAME##*.}"

"${SSH[@]}" "$PI_USER@$PI_HOST" "pkill -f '$KILL_PAT' 2>/dev/null; sleep 1; true"

# labwc spawns Xwayland on the first X11 client and its cold start (~4-5 s) can
# exceed the SDL display init wait in a cold session; trigger it first.
"${SSH[@]}" "$PI_USER@$PI_HOST" \
    "DISPLAY=:0 XAUTHORITY=/home/tuya/.Xauthority scrot -o /tmp/.ces_xwarm.png 2>/dev/null || true"

"${SSH[@]}" "$PI_USER@$PI_HOST" "\
    cd '$REMOTE_DIR' && \
    . ./ces_runtime.sh && \
    DISPLAY=:0 XAUTHORITY=/home/tuya/.Xauthority \
        setsid nohup './$BIN_NAME' > ces_run.log 2>&1 < /dev/null &"

"${SSH[@]}" "$PI_USER@$PI_HOST" "\
    sleep 5; pidof '$BIN_NAME' >/dev/null 2>&1 && echo running \
    || { echo 'not running'; tail -20 '$REMOTE_DIR/ces_run.log'; }"

echo "started; log: $REMOTE_DIR/ces_run.log"
