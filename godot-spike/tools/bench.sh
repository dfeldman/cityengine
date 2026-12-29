#!/bin/zsh
# Godot spike benchmark: each configuration once, vsync on (the display enforces it), printing one GODOT_RESULT line.
#   godot-spike/tools/bench.sh [secs] ; extra args after the secs go to every run (e.g. --shadows=1)
G=${GODOT:-$HOME/godot-tools/Godot.app/Contents/MacOS/Godot}
D=${DUMP:-$HOME/godot-tools/dump/louvre}
S=${1:-20}; shift 2>/dev/null
cd "$(dirname $0)/../project"
for cfg in "--label=static" "--label=traffic --traffic=80" "--label=life --traffic=80 --crowd=60" "--label=life-shadows --traffic=80 --crowd=60 --shadows=1" "--label=stress --traffic=400 --range=400 --crowd=400 --crowdrange=250"; do
  $G --path . -- --dump=$D --secs=$S --warm=5 ${=cfg} "$@" 2>&1 | grep GODOT_RESULT
done
