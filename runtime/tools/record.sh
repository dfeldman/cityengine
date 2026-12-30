#!/bin/bash
# Test recordings of the native game (not for release): Godot's Movie Maker (--write-movie, fixed fps, runs at whatever
# speed the machine manages) records a hands-off ride from launch; ffmpeg cuts the loading screen and encodes an MP4.
#
#   bash runtime/tools/record.sh OUT.mp4 CITY [QUALITY=desktop] [SECONDS=30] [SKIP=auto] [-- extra game args...]
#   env: REC_W / REC_H (1280x720), REC_FPS (30), REC_MAX_LOAD (240: movie seconds allowed for loading),
#        REC_SETTLE (0.5: seconds kept off after the ready frame), plus any game env (GP_TIME=night, GP_START_XZ=x,z, GP_SEED…)
#
# SKIP=auto (default): the game prints RIDE-READY frame=N (main.gd --rec-after-ready) once the start ring has streamed in
# and stayed idle, and quits SECONDS after it; the cut starts at that frame (+ REC_SETTLE). A number forces a fixed cut
# (the old behaviour; also the fallback when no ready line was printed). Holds the shared build/run lock (gp-lock.sh). The window size comes from a temporary override.cfg
# (Movie Maker ignores --resolution), removed afterwards.
set -u
OUT=${1:?out.mp4}; CITY=${2:?city}; Q=${3:-desktop}; SECS=${4:-30}; SKIP=${5:-auto}
shift $(( $# < 5 ? $# : 5 )); [ "${1:-}" = "--" ] && shift
W=${REC_W:-1280}; H=${REC_H:-720}; FPS=${REC_FPS:-30}
ROOT=$(cd "$(dirname "$0")/../.." && pwd); GD="$ROOT/runtime/godot"
TMP=$(mktemp -d); AVI="$TMP/rec.avi"
MAXLOAD=${REC_MAX_LOAD:-240}; SETTLE=${REC_SETTLE:-0.5}
FRAMES=$(( (SECS + MAXLOAD) * FPS ))  # a cap: with SKIP=auto the game quits SECONDS after its ready frame
REC_ARG=""; if [ "$SKIP" = auto ]; then REC_ARG="--rec-after-ready=$(awk -v s="$SECS" -v e="$SETTLE" -v r="$FPS" 'BEGIN { printf "%d", (s + e) * r + 2 }')"; else FRAMES=$(( (SECS + SKIP) * FPS )); fi
source "$ROOT/runtime/tools/gp-lock.sh"; gp_lock 7200 || exit 1
trap 'rm -f "$GD/override.cfg"; gp_unlock; rm -rf "${TMP:?}"' EXIT
printf '[display]\nwindow/size/viewport_width=%d\nwindow/size/viewport_height=%d\n' "$W" "$H" > "$GD/override.cfg"
( cd "$GD" && bash "$ROOT/runtime/tools/capped.sh" $(( FRAMES / 5 + 900 )) 900 "$TMP/godot.log" \
  ~/godot-tools/Godot.app/Contents/MacOS/Godot --path . --write-movie "$AVI" --fixed-fps "$FPS" --quit-after "$FRAMES" \
  -- --city="$CITY" --quality="$Q" --ride $REC_ARG "$@" ) || { echo "record: godot failed (log $TMP/godot.log)"; tail -5 "$TMP/godot.log"; exit 1; }
rm -f "$GD/override.cfg"
RF=$(grep -oE 'RIDE-READY frame=[0-9]+' "$TMP/godot.log" | head -1 | grep -oE '[0-9]+$')
if [ "$SKIP" = auto ]; then
  if [ -n "$RF" ]; then SKIP=$(awk -v f="$RF" -v r="$FPS" -v s="$SETTLE" 'BEGIN { printf "%.2f", f / r + s }')
  else SKIP=$(( MAXLOAD > 12 ? 12 : MAXLOAD )); echo "record: no RIDE-READY line; cutting a fixed ${SKIP}s"; fi
fi
echo "record: ready frame ${RF:-none}, cut ${SKIP}s"
ffmpeg -loglevel error -y -ss "$SKIP" -i "$AVI" -t "$SECS" -c:v libx264 -preset slow -crf 20 -pix_fmt yuv420p -movflags +faststart "$OUT" \
  || { echo "record: ffmpeg failed"; exit 1; }
echo "record: $OUT ($(du -h "$OUT" | cut -f1), ${SECS}s ${W}x${H}@${FPS}, $(grep -o 'recorded in [0-9:]*' "$TMP/godot.log"))"
