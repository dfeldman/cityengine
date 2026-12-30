cd /scratch/ce/people-test; G=/scratch/ce/game/people/runtime; T=$PWD/runtime; F=$(ls $G/build/*/CMakeFiles/cityride.dir/flags.make | head -1); C=$(grep -m1 -o '[^ ]*clang++[^ ]*' $(dirname $F)/build.make); echo $F $C
A=$(grep '^CXX_[A-Z]* =' $F | sed 's/^[A-Z_]* = //' | tr '\n' ' ' | sed "s#$G/engine/../g#$T/g#g; s#$G/geo#$T/geo#g; s#$G/godot#$T/godot#g")
for f in ${FILES:-cast_port ride_port}; do eval "nice -n 15 ${C:-clang++} $A -fsyntax-only $T/godot/src/$f.cpp" 2>&1 | grep -m6 error & done; wait; echo checked
