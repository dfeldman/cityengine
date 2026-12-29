#!/bin/zsh
# The Godot spike's demo: the Louvre slice dumped from the real game, C++ traffic and crowd, live HUD.
#   godot-spike/tools/demo.sh [dump path without extension] [extra bench flags, e.g. --skip=carkit]
# Keys: 1 replay the Babylon camera, 2 free fly (WASD QE, right-drag, shift), 3 chase a car, N next car, Esc quit.
G=${GODOT:-$HOME/godot-tools/Godot.app/Contents/MacOS/Godot}
D=${1:-$HOME/godot-tools/dump/opera4}; shift 2>/dev/null
cd "$(dirname $0)/../project" && exec $G --path . -- --dump=$D --traffic=80 --crowd=60 --demo=1 --realshaders=1 --post=1 "$@"
