#!/usr/bin/env bash
# Steam-aware Red Dead Redemption 2 launcher for CrossOver.
set -euo pipefail

: "${GAME_DRIVE:?Set GAME_DRIVE to your mounted game drive path}"
BOTTLE_NAME="${CX_BOTTLE_NAME:-rdr2-cx}"
BOTTLE_ROOT="${CX_BOTTLE_ROOT:-$GAME_DRIVE/CrossOver-Bottles}"
BOTTLE="$BOTTLE_ROOT/$BOTTLE_NAME"
CX_BIN="${CX_BIN:-/Applications/CrossOver.app/Contents/SharedSupport/CrossOver/bin}"
STEAM_LOG="$BOTTLE/drive_c/Program Files (x86)/Steam/logs/connection_log.txt"

dialog() {
  osascript -e "display dialog \"$1\" with title \"Red Dead Redemption 2\" buttons {\"OK\"} default button 1 with icon stop" >/dev/null 2>&1 || true
}

[ -d "$BOTTLE" ] || { dialog "Game drive or CrossOver bottle not found. Check GAME_DRIVE and CX_BOTTLE_NAME."; exit 1; }
[ -x "$CX_BIN/cxstart" ] || { dialog "CrossOver cxstart not found. Check CX_BIN."; exit 1; }

steam_alive() {
  pgrep -f "Program Files \(x86\)/Steam/Steam.exe" >/dev/null 2>&1
}

if ! steam_alive; then
  env CX_BOTTLE_PATH="$BOTTLE_ROOT" "$CX_BIN/cxstart" --bottle "$BOTTLE_NAME" \
    "C:\\Program Files (x86)\\Steam\\Steam.exe" -silent > "/tmp/rdr2-launcher-steam.log" 2>&1 &
fi

steam_logged_on() {
  [ -f "$STEAM_LOG" ] || return 1
  local on off
  on=$(grep -nF "[Logged On," "$STEAM_LOG" 2>/dev/null | tail -1 | cut -d: -f1)
  [ -n "$on" ] || return 1
  off=$(grep -nF "[Logged Off," "$STEAM_LOG" 2>/dev/null | tail -1 | cut -d: -f1)
  [ -z "$off" ] || [ "$on" -gt "$off" ]
}

for _ in $(seq 1 40); do
  steam_logged_on && break
  sleep 3
done

if ! steam_logged_on; then
  response=$(osascript -e 'display dialog "Steam login was not confirmed within 120 seconds. Launching anyway in 8 seconds. Click Cancel only if you want to abort." with title "Red Dead Redemption 2" buttons {"Cancel","Continue"} default button "Continue" giving up after 8' 2>/dev/null || true)
  case "$response" in
    *"button returned:Cancel"*) exit 1 ;;
  esac
fi

exec env CX_BOTTLE_PATH="$BOTTLE_ROOT" "$CX_BIN/cxstart" --bottle "$BOTTLE_NAME" \
  "C:\\Program Files (x86)\\Steam\\steamapps\\common\\Red Dead Redemption 2\\PlayRDR2.exe"
