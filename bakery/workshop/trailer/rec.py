# on the rented machine: python3 rec.py OUT WxH FPS "names,or,all" [sound] — each shot of shots.txt as pictures OUT/name/f0001.jpg, one after another
import os, subprocess, sys, threading, time, re
from concurrent.futures import ThreadPoolExecutor
from PIL import Image
D='/scratch/ce/game/trailer'; P=D+'/port'; out,size,fps,want=sys.argv[1:5]; W,H=map(int,size.split('x')); out=f'{D}/takes/{out}'
for l in open(D+'/'+os.environ.get('SHOTS','shots.txt')):
    if l[0]=='#' or not l.strip(): continue
    n,city,at,to,hour,wx,cam,skip,sec,*wait=l.strip().split('|')
    if want!='all' and n not in want.split(','): continue
    o=f'{out}/{n}'; subprocess.run(['rm','-rf',o]); os.makedirs(o); pipe=o+'/pipe'; os.mkfifo(pipe); k=[0]
    E=dict(os.environ, ENGINE_KITS='/scratch/ce/game/share/kits', GP_TEXCACHE='/scratch/ce/game/texcache', GP_TEXROOT=D, __GL_SHADER_DISK_CACHE_SKIP_CLEANUP='1', ENGINE_USER_DIR=o+'/user', GP_TIME=hour, GP_WEATHER=wx)
    if os.environ.get('XENV'): E.update(kv.split('=') for kv in os.environ['XENV'].split())
    if wait and wait[0]: E['GP_FILMWAIT']=wait[0]
    if len(wait)>1: E.update(kv.split('=') for kv in wait[1].split())
    if 'sound' in sys.argv: E['GP_SOUNDREC']=o+'/s.wav'; E['GP_SOUND']='0.8'
    pool=ThreadPoolExecutor(3); jobs=[]
    def read():
        with open(pipe,'rb') as f:
            while len(b:=f.read(W*H*4))==W*H*4:
                k[0]+=1; jobs.append(pool.submit(lambda b,i: Image.frombuffer('RGBA',(W,H),b,'raw','RGBA',0,1).convert('RGB').save(f'{o}/f{i:04d}.jpg',quality=95,subsampling=0),b,k[0]))
                if len(jobs)>12: jobs[-12].result()
    th=threading.Thread(target=read,daemon=True); th.start(); t0=time.time()
    view={'first':['--first'],'chase':[]}.get(cam,[f'--film-cam={cam}'])
    try: rc=subprocess.run([P+'/build/traced/run','--offscreen','--fresh',f'--city={city}',f'--size={size}','--quality=desktop',f'--film={pipe}',f'--film-fps={fps}',f'--film-at={at}',f'--film-to={to}',f'--film-skip={skip}',f'--film-s={sec}','--film-kmh=20',*view],cwd=P,env=E,stdout=open(o+'/log','w'),stderr=subprocess.STDOUT,timeout=1500).returncode
    except subprocess.TimeoutExpired: rc='timeout'
    if k[0]: th.join(30)
    pool.shutdown(); txt=open(o+'/log',errors='replace').read(); v=[float(x) for x in re.findall(r'"kmh":([\d.]+)',txt)]
    print(n,rc,k[0],'pics',(re.findall(r'FILM met.*',txt) or [''])[0],f'{time.time()-t0:.0f}s','kmh',v[0] if v else '',v[-1] if v else '',(re.findall(r'FILM end.*|FILM no.*|RIDE error.*',txt) or ['no end'])[-1][:130],flush=True)
