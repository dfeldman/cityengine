#!/bin/sh
# usage: sh runtime/shaders/tools/check.sh [name-substring]   -> OK/ERR per .gdshader (headless-free compile on the Mobile renderer)
# Any engine line containing error/warning/failed counts as a failure. Creates and removes the minimal project.godot (res:// = runtime/shaders).
G=/Users/dfeldman/godot-tools/Godot.app/Contents/MacOS/Godot
cd "$(dirname "$0")/.." || exit 1
printf 'config_version=5\n[application]\nconfig/name="shader-check"\n[rendering]\nrenderer/rendering_method="mobile"\n' > project.godot
$G --path . --rendering-method mobile --resolution 64x64 --script res://tools/shader-check.gd -- "$1" 2>&1 | awk '
/^CHECK /{ if (f != "" && !bad) print "OK   " f; f=$2; bad=0; next }
/[Ee][Rr][Rr][Oo][Rr]|[Ww][Aa][Rr][Nn][Ii][Nn][Gg]|[Ff][Aa][Ii][Ll]/ { if (f != "") { if (!bad) print "ERR  " f; bad=1; if (n[f]++ < 10) print "     " $0 } }
END{ if (f != "" && !bad) print "OK   " f }' | cut -c1-200
rm -rf project.godot .godot *.uid
