#!/bin/bash
# Test recordings of the native game (not for release): Godot's Movie Maker (--write-movie, fixed fps, runs at whatever
# speed the machine manages) records a hands-off ride from launch; ffmpeg cuts the loading screen and encodes an MP4.
#
#   bash port/tools/record.sh OUT.mp4 CITY [QUALITY=desktop] [SECONDS=30] [SKIP=12] [-- extra game args...]
#   env: REC_W / REC_H (1280x720), REC_FPS (30), plus any game env (GP_TIME=night, GP_START_XZ=x,z, GP_SEED…)
#
# SKIP is the seconds of movie time cut from the start (loading + start); raise it when the clip opens on the
# loading screen. Holds the shared build/run lock (gp-lock.sh). The window size comes from a temporary override.cfg
# (Movie Maker ignores --resolution), removed afterwards.
set -u
OUT=${1:?out.mp4}; CITY=${2:?city}; Q=${3:-desktop}; SECS=${4:-30}; SKIP=${5:-12}
shift $(( $# < 5 ? $# : 5 )); [ "${1:-}" = "--" ] && shift
W=${REC_W:-1280}; H=${REC_H:-720}; FPS=${REC_FPS:-30}
ROOT=$(cd "$(dirname "$0")/../.." && pwd); GD="$ROOT/port/godot"
TMP=$(mktemp -d); AVI="$TMP/rec.avi"
FRAMES=$(( (SECS + SKIP) * FPS ))
source "$ROOT/port/tools/gp-lock.sh"; gp_lock 7200 || exit 1
trap 'rm -f "$GD/override.cfg"; gp_unlock; rm -rf "${TMP:?}"' EXIT
printf '[display]\nwindow/size/viewport_width=%d\nwindow/size/viewport_height=%d\n' "$W" "$H" > "$GD/override.cfg"
( cd "$GD" && bash "$ROOT/port/tools/capped.sh" $(( FRAMES / 5 + 900 )) 900 "$TMP/godot.log" \
  ~/godot-tools/Godot.app/Contents/MacOS/Godot --path . --write-movie "$AVI" --fixed-fps "$FPS" --quit-after "$FRAMES" \
  -- --city="$CITY" --quality="$Q" --ride "$@" ) || { echo "record: godot failed (log $TMP/godot.log)"; tail -5 "$TMP/godot.log"; exit 1; }
rm -f "$GD/override.cfg"
ffmpeg -loglevel error -y -ss "$SKIP" -i "$AVI" -t "$SECS" -c:v libx264 -preset slow -crf 20 -pix_fmt yuv420p -movflags +faststart "$OUT" \
  || { echo "record: ffmpeg failed"; exit 1; }
echo "record: $OUT ($(du -h "$OUT" | cut -f1), ${SECS}s ${W}x${H}@${FPS}, $(grep -o 'recorded in [0-9:]*' "$TMP/godot.log"))"
