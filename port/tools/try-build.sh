#!/bin/zsh
# try-build.sh — sets aside a copy of the build that works now, for the owner to ride: ~/CityRide. Later edits and builds here do not touch it.
# The copy: program, shaders, settings, the small public folders. City tiles and models stay links (they are shared and only grow).
# ~/CityRide/Paris.command and "San Francisco.command" open it with a double click. VERSION.txt says what it is.
set -e; setopt null_glob
P=${0:A:h:h}; R=${P:h}; T=${TRY:-$HOME/CityRide}; N=$T/new; rm -rf $N; mkdir -p $N/port/build $N/public
cp -c $P/build/traced/cityride $N/cityride
for d in assets shaders geo godot tune engine; do cp -cR $P/$d $N/port/$d; done
mkdir $N/port/build/shaders; cp -c $P/build/shaders/metal_macos.json $N/port/build/shaders/
for f in $R/public/*; do if [[ -L $f ]]; then ln -s ${f:A} $N/public/${f:t}; else cp -cR $f $N/public/; fi; done
for d in data src tools assetkit node_modules; do [[ -e $R/$d ]] && ln -s ${R}/$d $N/$d; done
print "$(date '+%d %B %Y %H:%M'), commit $(git -C $P log -1 --format='%h %s')" > $T/VERSION.txt
rm -rf $T/old; [[ -d $T/game ]] && mv $T/game $T/old; mv $N $T/game
for c in "Paris:paris-centre" "San Francisco:san-francisco"; do f="$T/${c%%:*}.command"; print -r -- '#!/bin/zsh
cd "${0:A:h}"; exec ./game/cityride --repo="$PWD/game" --city='${c##*:}' "$@"' > $f; chmod +x $f; done
cat $T/VERSION.txt
