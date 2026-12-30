#!/bin/sh
# the map alone against the engine's renderer: test/build.sh && /Users/dfeldman/cityengine/runtime/build/engine-map/map_test paris-centre
set -e
R=/Users/dfeldman/cityengine/runtime; E=$R/engine; B=$R/build/engine-map; T=$E/third_party
mkdir -p $B $R/build/map-shots
INC="-I$E/include -I$E/src -I$E/app -I$E/app/map -I$R/base -I$R/geo -I$R/godot/src -I$T/stb -I$T/cgltf -I$T/sokol -I$T/sokol/util -I$T/meshoptimizer/src -I$T/libwebp -I$T/libwebp/src -I$T/astc-encoder/include -I$T/astc-encoder/source"
F="-std=gnu++17 -O2 -ffp-contract=off -fexceptions"
[ -f $B/fonts.cpp ] || python3 $E/tools/embed.py $B/fonts.cpp kFontSemi=$T/fonts/OpenSans-SemiBold.ttf kFontBold=$T/fonts/OpenSans-ExtraBold.ttf
for f in $E/src/scene.cpp $E/src/image.cpp $E/src/text.cpp $E/src/render.cpp $B/fonts.cpp; do o=$B/$(basename $f .cpp).o; [ $o -nt $f ] || clang++ $F -w $INC -c $f -o $o; done
[ $B/platform.o -nt $E/src/platform_apple.mm ] || clang++ $F -w $INC -c $E/src/platform_apple.mm -o $B/platform.o
pids=""
for f in $E/app/map/*.cpp $E/app/map/test/map_test.cpp; do clang++ $F -Wall -Wno-unused-function -Wno-missing-field-initializers -Wno-misleading-indentation $INC -c $f -o $B/$(basename $f .cpp).o & pids="$pids $!"; done
for p in $pids; do wait $p; done
clang++ $B/*.o $R/build/engine/libvendor.a -lz -framework Metal -framework QuartzCore -framework Cocoa -o $B/map_test
