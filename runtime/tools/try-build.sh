#!/bin/zsh
# try-build.sh — sets aside a copy of the build that works now, for the owner to ride: ~/CityRide. Later edits and builds here do not touch it.
# The copy: program, shaders, settings, the small public folders. City tiles and models stay links (they are shared and only grow).
# ~/CityRide/Paris.command and "San Francisco.command" open it with a double click. VERSION.txt says what it is.
set -e; setopt null_glob extended_glob
P=${0:A:h:h}; R=${P:h}; T=${TRY:-$HOME/CityRide}
bash $P/tools/need-binaries.sh   # a copy without them would be kept in silence
python3 $P/tools/postbake.py --check $(python3 $P/tools/postbake/city_list.py --ids)   # stops here when a list is missing or outdated
B=${BUILD:-$P/build/engine}   # the build that is set aside; it must be as new as the code (30 Dec 2026: it took build/traced, six days old)
code=$(git -C $R log -1 --format=%ct -- runtime/geo runtime/base runtime/godot runtime/engine)
(( $(stat -f %m $B/cityride) >= code )) || { print "try-build: $B/cityride is older than the last change of the code: build it first (cmake --build $B -j 2)"; exit 1 }
python3 $P/engine/tools/bake_shaders.py | tail -1   # (the build does not see a change in a shader that others include; seconds when nothing changed)
G=game-$(date +%m%d-%H%M); N=$T/$G; rm -rf $N; mkdir -p $N/runtime/build $N/public
cp -c $B/cityride $N/cityride
for d in assets data shaders geo godot tune engine; do cp -cR $P/$d $N/runtime/$d; done
python3 $P/engine/tools/metal_libs.py | tail -1 || true   # programs compiled ahead (.libs): seconds when nothing changed; without Xcode the game compiles the texts itself
mkdir $N/runtime/build/shaders; cp -c $P/build/shaders/metal_macos.(json|libs) $N/runtime/build/shaders/
for f in $R/public/*; do if [[ -L $f ]]; then ln -s ${f:A} $N/public/${f:t}; else cp -cR $f $N/public/; fi; done
for d in data src tools assetkit node_modules; do [[ -e $R/$d ]] && ln -s ${R}/$d $N/$d; done
print "$(date '+%d %B %Y %H:%M'), commit $(git -C $P log -1 --format='%h %s')" > $T/VERSION.txt
# a ride that is going on keeps its own files: every build has its folder, and folders that no running game uses go, but for the newest two
for d in ${(On)$(print -l $T/game* $T/old(N))}; do [[ -d $d ]] || continue; (( ++k > 2 )) && ! ps -Ao command | grep -qE "[r]epo=$d |$d/[c]ityride" && rm -rf $d; done
for c in "Paris:paris-centre" "San Francisco:san-francisco"; do f="$T/${c%%:*}.command"; print -r -- '#!/bin/zsh
cd "${0:A:h}"; [[ -f .graphics-reset.py ]] && python3 -I .graphics-reset.py && rm -f .graphics-reset.py; exec ./'$G'/cityride --repo="$PWD/'$G'" --city='${c##*:}' "$@"' > $f; chmod +x $f; done
cat $T/VERSION.txt
