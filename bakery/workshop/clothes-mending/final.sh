# final.sh — build, mend all, rank, gate (gate.py), mend only those that pass -> final.bin, strip before/after
P=/Users/OWNER/cityengine/.claude/worktrees/port-traced/port; B=$P/build/live/clothes-tools
zsh $B/r.sh build "tests/cloth_test tools/people/cast-mend" 2>&1 | grep -i 'error' | head -5
scp -q $B/gate.py ml1.internal:/scratch/ce/cloth/
ssh ml1.internal "cd /scratch/ce/cloth; nice port/build/cast-mend before.bin new.bin > mend.log && CAST=new.bin nice port/build/cloth_test rank r_new.tsv | head -1 && python3 gate.py && nice port/build/cast-mend before.bin final.bin \$(cat only.txt) | tail -1; CAST=before.bin CASTB=final.bin port/build/cloth_test strip=a.jpg what=20:plaina1:0,3:plaina1:0,6:run1:0,2:run1:0,14:plaina1:0,18:rusheda0:0"
for f in a.jpg final.bin; do scp -q ml1.internal:/scratch/ce/cloth/$f $B/; done
python3 -I -c "
from PIL import Image
i=Image.open('$B/a.jpg').convert('RGB'); i.thumbnail((900,900)); i.save('$P/build/live/clothes.jpg',quality=85); print(i.size)"
