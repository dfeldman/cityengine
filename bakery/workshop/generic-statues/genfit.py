#!/usr/bin/env python3
"""genfit.py DIR:NAME:huny|trel:YAW:TRIANGLES:HEIGHT:OUT ... : a skin on ml1 -> gs-OUT.lod0..2.glb in NEUTRAL grey with dark crevices (the look comes from the shader), row in assets/statue-models-generic.json. DIR props or genstat. Processor only."""
import json, os, subprocess, sys
P=os.path.abspath(os.path.dirname(os.path.abspath(__file__))+'/../../..'); H=P+'/build/live/genstat'; R=P+'/build/statues-recipe'; B='/scratch/bh'; KIT=os.path.expanduser('~/assetkit/public/img2glb/webp'); BL='~/apps/blender-4.5.15-linux-x64/blender'
ssh=lambda c: subprocess.run(['ssh','ml1.internal',c],capture_output=True,text=True).stdout; W=H+'/mk'; os.makedirs(W,exist_ok=True); F=P+'/assets/statue-models-generic.json'
own=json.load(open(F)) if os.path.exists(F) else dict(region='generic',models={}); ids=[]; lst=[]
for a in sys.argv[1:]:
    d,n,eng,y,tris,h,out=a.split(':'); tris=int(tris); h=float(h); yaw=(float(y)+(180 if eng=='huny' else 0))%360; i='gs-'+out
    deep=float(ssh(f'~/assetkit/tools/img2glb/.venv/bin/python {B}/props/depth.py {B}/{d}/game/p-{n}-{eng}.glb {yaw} {h}') or 0); ids.append(i)
    json.dump([dict(id=i,colour=[.5,.5,.5],dark=[.15,.15,.15],ao_floor=.05,ao_pow=.9,ao=1.0,mottle=.06,lods=[[tris,512],[max(300,tris//4),256],[max(150,tris//14),128]],parts=[dict(raw=f'p-{n}-{eng}-solid',yaw=yaw,h=h,x=0,y=-deep/2)])],open(f'{W}/{i}.json','w'))
    own['models'][i]=dict(front={'girl-reading':'+x','soldier':'+x','bust-moustache':'-x'}.get(out,'+z'),axis='y',metres=h,material='gs-bronze',lods=3,path=f'public/img2glb/webp/{i}/{i}.lod{{lod}}.glb')
subprocess.run(['rsync','-a',W+'/',f'ml1.internal:{B}/mk/'])
print(ssh(f"cd {B}; export CUDA_VISIBLE_DEVICES=; echo {' '.join(ids)} | tr ' ' '\\n' | xargs -P 4 -I@ sh -c 'mkdir -p mk/@; UVDIR={B}/mk/@ nice -n 15 {BL} -b -P make.py -- mk/@.json > mk/@.txt 2>&1; echo @ $(grep -hE \"SIZE|rror\" mk/@.txt | head -2)'")[-2500:])
for i in ids:
    t=f'{H}/out/{i}'; os.makedirs(t,exist_ok=True); subprocess.run(['rsync','-a',f'ml1.internal:{B}/out/{i}/',t+'/']); lst+=[f'{t}/{i}.lod{k}.glb\t{KIT}/{i}/{i}.lod{k}.glb\t0' for k in (0,1,2)]
open(W+'/list.txt','w').write('\n'.join(lst)); subprocess.run(['node','ktx2webp.mjs',W+'/list.txt'],cwd=R,stdout=subprocess.DEVNULL)
own['models']={k:v for k,v in own['models'].items() if os.path.exists(f'{KIT}/{k}/{k}.lod2.glb')}; json.dump(own,open(F,'w'),separators=(',',':')); print(len(own['models']),'models in the index')
