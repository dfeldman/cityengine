# look.sh out.jpg yaws id... : from the assetkit webp copies (or a path)
S=/private/tmp/claude-501/s/488744139080/scratchpad; cd $S; o=$1; y=$2; shift 2; F=
ssh ml1.internal 'rm -rf /scratch/bh/look; mkdir -p /scratch/bh/look/in'
for i in $@; do f=$i; [ -f $f ] || for k in webp sf guided paris; do g=$HOME/assetkit/public/img2glb/$k/$i/$i.lod0.glb; [ -f $g ] && { f=$g; break; }; done; scp -q $f ml1.internal:/scratch/bh/look/in/$(basename $f); done
scp -q tools/look.py ml1.internal:/scratch/bh/; ssh ml1.internal "cd /scratch/bh/look; ~/apps/blender-4.5.15-linux-x64/blender -b -P ../look.py -- out $y in/*.glb 2>&1 | grep 'LOOK\|Error'"
rm -rf look; scp -qr ml1.internal:/scratch/bh/look/out look; python3 -I - $o $y <<'P'
import sys,glob,os
from PIL import Image,ImageDraw
fs=sorted(glob.glob('look/*.png')); n=len(sys.argv[2].split(',')); s=Image.new('RGB',(n*300,len(fs)//n*300))
for k,f in enumerate(fs): im=Image.open(f).convert('RGB'); s.paste(im,(k%n*300,k//n*300)); ImageDraw.Draw(s).text((k%n*300+4,k//n*300+4),os.path.basename(f)[:-4],fill=(255,60,60))
s.save(sys.argv[1],quality=82)
P
