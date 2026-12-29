#!/bin/zsh
# look.sh TAKES OUT.jpg [columns] [pictures a shot] [width] [names]: a contact sheet made on the rented machine
cd /Users/OWNER/cityengine/.claude/worktrees/port-traced/port/build/live/trailer || exit 1
ssh -p RENTED_PORT root@RENTED_HOST "cd /scratch/ce/game/trailer/takes/$1 && python3 - ${3:-2} ${4:-3} ${5:-1300} ${6:-all}" > $2 <<'P'
import sys,os,glob,io
from PIL import Image,ImageDraw
col,n,w=map(int,sys.argv[1:4]); want=sys.argv[4]; S=[d.split('|')[0] for d in open('/scratch/ce/game/trailer/shots.txt') if d[0]!='#']; S=[s for s in S if os.path.isdir(s) and (want=='all' or s in want.split(','))]; c=w//(col*n); rows=[]
for s in S:
    f=sorted(glob.glob(s+'/f*.jpg'))
    if not f: continue
    P=[Image.open(f[round(i*(len(f)-1)/max(1,n-1))]) for i in range(n)]; h=round(c*P[0].height/P[0].width); r=Image.new('RGB',(c*n,h))
    for i,p in enumerate(P): r.paste(p.resize((c,h),Image.LANCZOS),(i*c,0))
    d=ImageDraw.Draw(r); d.rectangle((0,0,70,11),fill=0); d.text((2,0),s,fill=(255,255,0)); rows.append(r)
H=rows[0].height; sh=Image.new('RGB',(c*n*col,H*-(-len(rows)//col)))
for i,r in enumerate(rows): sh.paste(r,(i%col*c*n,i//col*H))
b=io.BytesIO(); sh.save(b,'JPEG',quality=82); sys.stdout.buffer.write(b.getvalue())
P
