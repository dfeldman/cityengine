import json,os,subprocess,sys,time
H=os.path.dirname(os.path.abspath(__file__)); O=H+'/out'; os.makedirs(O,exist_ok=True)
ART='. Editorial magazine photograph or artwork seen flat, edge to edge, calm empty area at the top for a title, no text, no letters, no numbers, no logo, no brand, no frame, no known person.'
sh=lambda *c:subprocess.run(c,capture_output=True)
def busy(): return os.path.exists('/scratch/ce/game/gpu-busy') or int(sh('nvidia-smi','--query-gpu=memory.used','--format=csv,noheader,nounits').stdout or b'99999')>600
free=0; t0=time.time()
while free<4:                     # the card must be free for a minute: others take turns
    free=0 if busy() else free+1; time.sleep(15)
    if time.time()-t0>7200: sys.exit('card never free')
open('/scratch/ce/game/gpu-busy','w').write('kiosk covers, FLUX, about 15 minutes\n')
try:
    print(sh('bash','-lc','mlmode image').stdout.decode()[-150:],flush=True)
    for l in open(H+'/covers.txt'):
        if l[0]=='#' or '|' not in l: continue
        n,p=l.strip().split('|'); f=f'{O}/{n}.png'
        if os.path.exists(f): continue
        w,h=(832,576) if n[:2]=='n_' else (640,832)
        for k in range(3):
            t=time.time(); r=sh('curl','-sf','-m','300','http://localhost:9000/api/image','-H','Content-Type: application/json','-d',json.dumps(dict(prompt=p+ART,width=w,height=h,steps=4,seed=700+k)))
            ok=r.stdout[:4]==b'\x89PNG'; print(n,f'{time.time()-t:.1f}','ok' if ok else 'FAILED',flush=True)
            if ok: open(f,'wb').write(r.stdout); break
            time.sleep(20)
finally:
    print(sh('bash','-lc','mlmode off').stdout.decode()[-80:]); os.remove('/scratch/ce/game/gpu-busy')
