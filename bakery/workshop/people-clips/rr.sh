cd /private/tmp/claude-501/s/488744139080/scratchpad/riders2; zsh mt.sh 'for a in "cite-mini posts=1" "sf-mini posts=1" "cite-mini what=run strip=r1.jpg" "sf-mini what=run n=2 strip=r2.jpg"; do nice -n 15 ./motion_test $a & done; wait'; scp -q 'ml1.internal:/scratch/ce/people-test/r?.jpg' . ; python3 -c "
from PIL import Image
a=[Image.open(f'r{i}.jpg') for i in (1,2)];o=Image.new('RGB',(a[0].width,sum(i.height for i in a)));y=0
for i in a:o.paste(i,(0,y));y+=i.height
o.save('rr.jpg')"
