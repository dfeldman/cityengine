#!/bin/zsh
# sizes, form, loudness and the contact sheet
cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port/build/live/trailer
for f in out/*.mp4; do echo $f $(stat -f %z $f) $(ffprobe -v error -show_entries stream=codec_name,width,height,pix_fmt,r_frame_rate,duration -of csv=p=0 $f) $(ffmpeg -hide_banner -i $f -af ebur128=peak=true -f null - 2>&1 | grep -E "^ +(I|Peak):" | tail -2); done
python3 - <<'P'
import subprocess, glob
from PIL import Image
r=[]
for f,n,w,h in (('short',14,185,104),('splash',21,185,104),('vertical',14,92,164)):
    p=sorted(glob.glob(f'out/trailer-{f}*.mp4'))[0]; c=1295//w; subprocess.run(['ffmpeg','-v','error','-y','-i',p,'-vf',f'fps={0.5 if f!="splash" else 0.4},scale={w}:{h},tile={c}x{-(-n//c)}','-frames:v','1','t.png']); r.append(Image.open('t.png').convert('RGB'))
S=Image.new('RGB',(1295,244))
for i,n in enumerate(['sf-dawn','sf-day','sf-dusk','sf-night','paris-dawn','paris-day','paris-dusk','paris-night']): S.paste(Image.open(f'out/splash/{n}.jpg').resize((213,122)),(i%4*213,i//4*122))
S.paste(Image.open('out/og.jpg').resize((440,231)),(854,0)); r.append(S)
s=Image.new('RGB',(1295,sum(x.height for x in r))); y=0
for x in r: s.paste(x,(0,y)); y+=x.height
s.save('sheet.jpg',quality=80); print(s.size)
P
rm -f t.png
