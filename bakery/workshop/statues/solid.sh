rsync -a tools/solid.py ml1.internal:/scratch/bh/; ssh ml1.internal "cd /scratch/bh; rm -rf pic3; mkdir pic3; ~/apps/blender-4.5.15-linux-x64/blender -b -P solid.py -- $1 $2 $3 $4 $5 2>&1 | grep 'PART\|rror\|line' | head -8"; rm -rf pic3; rsync -a ml1.internal:/scratch/bh/pic3/ pic3/; python3 -I - <<'P'
from PIL import Image,ImageDraw
import glob
f=sorted(glob.glob('pic3/*.png')); s=Image.new('RGB',(260*4,720))
for i,x in enumerate(f[:8]): s.paste(Image.open(x).convert('RGB'),(i%4*260,i//4*360)); ImageDraw.Draw(s).text((i%4*260+4,i//4*360+4),x[-8:-4],fill='red')
s.save('s8.jpg')
P
