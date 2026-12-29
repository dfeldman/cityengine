# goods preview on ml1: gv.sh [near 1/0]
P=/Users/OWNER/cityengine/.claude/worktrees/port-traced/port; H=ml1.internal; D=/scratch/ce/goods
ssh -o BatchMode=yes $H mkdir -p $D/tests && rsync -a --delete $P/geo $H:$D/ && rsync -a $P/tests/goods_view.cpp $H:$D/tests/ && ssh -o BatchMode=yes $H "cd $D && nice -n 15 g++ -std=c++20 -O1 -w -Igeo tests/goods_view.cpp -o gv -lz && ./gv g.ppm ${1:-1}" && rsync -a $H:$D/g.ppm $P/build/live/letters/g.ppm && cd $P/build/live/letters && python3 -I -c "
from PIL import Image; Image.open('g.ppm').save('g.png')"
