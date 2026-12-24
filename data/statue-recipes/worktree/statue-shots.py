#!/usr/bin/env python3
"""statue-shots.py CITY OUT.jpg id[:turn[:far]] ... — pictures of placed statues from their front (turn: degrees more; far: times the distance), 4 across with names; ids or lat,lon,bearing,height"""
import json,os,subprocess,sys
from PIL import Image,ImageDraw
P='/Users/dfeldman/cityengine/.claude/worktrees/port-traced/port'; W=P+'/../public/landmarks/'; city,out,*ids=sys.argv[1:]; R={}
for f in (['san-francisco-statues'] if city[0]=='s' else ['paris-statues-img2glb','paris-statues']):
    for e in json.load(open(W+f+'.json')): R[e['id']]=e
I={}
for r in('sf','paris'): I.update(json.load(open(f'{P}/assets/statue-models-{r}.json'))['models'])
H={}
hf=f'{P}/build/live/at-{city}.tsv.hosts'
o=(37.7749,-122.4194) if city[0]=='s' else (48.8605,2.332)
if os.path.exists(hf):
    for l in open(hf): c=l.split('\t'); H[c[1]]=c
V=[];N=[]
for s in ids:
    if s.startswith('ll='): V.append(s); N.append(s[:40]); continue
    p=s.split(':'); turn=float(p[1]) if len(p)>1 and p[1] else 20; far=float(p[2]) if len(p)>2 else 1
    if ',' in p[0]: la,lo,b,h=map(float,p[0].split(',')); foot=0; y=None
    else:
        e=R[p[0]]; m=I.get(e.get('asset'),{}); h=e.get('height',m.get('metres',3)); foot=sum(g['h'] for g in e.get('pylon',[]))+(e.get('plinth') or [0,0,0])[2]
        if 'plinth' not in e and m.get('plinth',{}).get('state')=='needed' and 'size' in m['plinth']: foot+=m['plinth']['size'][2]
        if 'lat' not in e: print('attached, give a place:',p[0]); continue
        la,lo,b=e['lat'],e['lon'],e.get('bearing',0)
    t=h+foot; d=max(3.2,1.5*t+1.5)*far; V.append(f'll={la},{lo} bearing={(b+turn)%360:.0f} dist={d:.1f} up={max(1.7,min(foot+h*.5,4)):.1f} aim={t*.52:.1f}'); N.append(p[0][:34])
subprocess.run(['python3',P+'/tools/ml1-live.py','shot',out,*V,'--at=statues','--w=1320'],check=True)
im=Image.open(out); n=len(V); w=im.width//2; h=im.height//((n+1)//2) if n>1 else im.height; w=im.width//(1 if n==1 else 2); s=Image.new('RGB',(4*330,-(-n//4)*330)); D=ImageDraw.Draw(s)
for k in range(n):
    c=im.crop((k%2*w,k//2*h,k%2*w+w,k//2*h+h)) if n>1 else im; q=min(c.size); c=c.crop(((c.width-q)//2,(c.height-q)//2,(c.width+q)//2,(c.height+q)//2)).resize((330,330)); s.paste(c,(k%4*330,k//4*330)); D.text((k%4*330+5,k//4*330+4),N[k],fill=(255,40,40))
s.save(out,quality=85); print('FIN')
