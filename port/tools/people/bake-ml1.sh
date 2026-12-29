#!/bin/bash
# bake-ml1.sh — makes assets/people on the owner's Linux box (tools/ml1.sh): sends the sources and the clothes they need, dresses the people, packs them, brings the files back.  Run from anywhere.
set -e; cd "$(dirname "$0")/../.."; H=ml1.internal; R=/dev/shm/ce/people; S="ssh -o BatchMode=yes $H"; T=/Users/dfeldman/cityengine/research/teststreet
$S mkdir -p $R/Downloads $R/src/source $R/port/build/people-dress $R/port/assets/people $R/port/engine/third_party/meshoptimizer
grep -oE '\}\}, \{[^}]*\}' tools/people/dressed.inc | grep -oE '"[^"]+"' | tr -d '"' | sort -u | sed 's/$/.glb/' > build/outfits.txt
rsync -a --files-from=build/outfits.txt ~/Downloads/ $H:$R/Downloads/; rsync -aL $T/source/100style $H:$R/src/source/; rsync -aL /Users/dfeldman/avatarkit/public/mh $H:$R/; rsync -a /Users/dfeldman/avatarkit/src/body/mhbase.json $H:$R/mh/
rsync -aL base geo tools $H:$R/port/; rsync -aL engine/third_party/stb $H:$R/port/engine/third_party/; rsync -aL engine/third_party/meshoptimizer/src $H:$R/port/engine/third_party/meshoptimizer/
$S "cd $R/port && export HOME=$R PEOPLE_SRC=$R/src/ PEOPLE_MH=$R/mh/ && F='-std=c++20 -O2 -ffp-contract=off -w -Ibase -Igeo -Itools/people -Iengine/third_party/stb -Iengine/third_party/meshoptimizer/src' && g++ \$F tools/people/dress-bake.cpp -o build/dress-bake -lz -lpthread && g++ \$F tools/people/people-bake.cpp engine/third_party/meshoptimizer/src/*.cpp -o build/people-bake -lz -lpthread && rm -f build/people-dress/*.jpg assets/people/* && build/dress-bake > build/people-dress/log.txt && grep -E 'UNDRESSED|layers' build/people-dress/log.txt  | tail -3 && build/people-bake | tail -1 && test -s assets/people/cast.bin"
rm -f assets/people/*; rsync -a $H:$R/port/assets/people/ assets/people/; rsync -a --exclude='*.jpg' $H:$R/port/build/people-dress/ build/people-dress/; du -sh assets/people
echo "NOT MENDED: clothes tear until tools/people/cast-mend has gone over cast.bin (build/live/clothes-tools/final.sh)"
