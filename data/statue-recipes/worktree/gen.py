# gen.py name:model:seed ...   raw meshes into /scratch/bh/raw
import sys,shutil,time,os
from pathlib import Path
sys.path.insert(0,'/home/dfeldman/assetkit/tools/img2glb')
from lib import modly,spec
B=Path('/scratch/bh'); (B/'raw').mkdir(exist_ok=True)
for a in sys.argv[1:]:
    n,m,s=a.split(':'); out=B/'raw'/f'{n}-{m[:4]}-{s}.glb'
    if out.exists(): continue
    t=time.time(); g=spec.MODELS[m]
    try:
        p=modly.run_retrying(g['modly'],B/'cut'/f'{n}.png',{**g['params'],'seed':int(s)},'bh'); shutil.move(str(p),out); print(out.name,round(time.time()-t),'s',out.stat().st_size,flush=True)
    except Exception as e: print(a,'FAILED',str(e)[-300:],flush=True)
