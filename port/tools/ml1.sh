#!/bin/bash
# ml1.sh — heavy C++ tests and rides on the owner's Linux box (24 threads, 110 GB), so that this Mac keeps its memory. Everything there lives in /scratch/ce; `clean` removes it.
#   tools/ml1.sh sync                      the sources (seconds), the two cities' tiles the first time (~800 MB)
#   tools/ml1.sh build NAME [cxxflags]     tests/NAME.cpp -> bin/NAME there (g++ -O2)
#   tools/ml1.sh run 'bin/NAME args…'      runs it there, in port/ (several may run at once); output comes back
#   tools/ml1.sh get REMOTE LOCAL          a file or folder back, from port/
set -e; H=ml1.internal; R=/scratch/ce; P=$(cd "$(dirname "$0")/.." && pwd); W=$(cd "$P/.." && pwd); SSH="ssh -o BatchMode=yes $H"; c=$1; shift || true
sync_() { $SSH mkdir -p $R/port/build $R/port/bin $R/public/cities $R/data; rsync -a --delete "$P/base" "$P/geo" "$P/tests" "$P/tune" $H:$R/port/; rsync -aL "$P/engine/include" "$P/engine/src" $H:$R/port/engine/ 2>/dev/null || true
  for d in src/city data/appearance public/landmarks port/assets/statue-models-paris.json port/assets/statue-models-sf.json; do [ -e "$W/$d" ] && $SSH mkdir -p "$R/$(dirname $d)" && rsync -aL "$W/$d" "$H:$R/$(dirname $d)/"; done
  rsync -aL --prune-empty-dirs --max-size=20m --exclude='/cities' --include='*/' --include='*.json' --exclude='*' "$W/public/" $H:$R/public/   # atlases, landmarks, signs: the text files
  rsync -aL --max-size=20m --include='*/' --include='*.json' --include='*.bin' --exclude='*' "$P/assets" $H:$R/port/ 2>/dev/null || true
  for x in ${CITIES:-paris-centre san-francisco}; do rsync -aL "$W/public/cities/$x" $H:$R/public/cities/; done; }
case $c in
  sync) sync_ ;;
  build) n=$1; shift || true; sync_; $SSH "cd $R/port && g++ -std=c++17 -O2 -w -DENGINE_REPO='\"$R\"' -ffp-contract=off -Ibase -Igeo -Igeo/ride -Igeo/sim -Iengine/include $* tests/$n.cpp -o bin/$n -lpthread -lz 2>&1 | grep -E 'error|undefined' | head -20; ls -la bin/$n | awk '{print \$5, \$9}'" ;;
  run) $SSH "cd $R/port && $*" ;;
  get) rsync -a "$H:$R/port/$1" "$2" ;;
  clean) $SSH rm -rf $R ;;
  *) sed -n 2,7p "$0" ;;
esac
