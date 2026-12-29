P=/Users/OWNER/cityengine/.claude/worktrees/port-traced/port; B=$P/build/live/clothes-tools; zsh $B/r.sh build "tests/cloth_test tools/people/cast-mend"
W=1:plaina1:0,6:run1:0,3:run1:0,33:run1:0,18:rusheda0:0,20:run0:0,0:plaina1:0,19:plaina1:0,32:rusheda0:0,2:run1:0
zsh $B/r.sh "port/build/cast-mend port/assets/people/cast.bin new.bin > mend.log; tail -1 mend.log; sort -t' ' -k25 mend.log | head -0; CAST=new.bin port/build/cloth_test rank r_new.tsv; cut -f1,2,4-15 r_new.tsv | head -14; CASTB=new.bin port/build/cloth_test strip=a.jpg what=$W"
scp -q ml1.internal:/scratch/ce/cloth/a.jpg $B/a1.jpg; scp -q ml1.internal:/scratch/ce/cloth/new.bin $B/new.bin
python3 -I -c "
from PIL import Image
i=Image.open('$B/a1.jpg'); w,h=i.size; o=Image.new('RGB',(w//2,h*2)); o.paste(i.crop((0,0,w//2,h)),(0,0)); o.paste(i.crop((w//2,0,w,h)),(0,h)); o=o.resize((900,int(900*2*h/(w//2)))); o.save('$B/a1s.jpg',quality=88); print(o.size)"
