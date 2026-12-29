# get.py name=key:index ... : 1280 px picture to gen/full, credit to gen/picked.json
import json,os,re,sys,time,urllib.request
S='/private/tmp/claude-501/s/488744139080/scratchpad/gen/'; D={}
for f in('cat','pre','geo','cat2'):
    if os.path.exists(S+f+'.json'): D.update(json.load(open(S+f+'.json')))
P=json.load(open(S+'picked.json'))
for a in sys.argv[1:]:
    n,k=a.split('='); k,j=k.rsplit(':',1); r=D[k][int(j)]; P[n]=r; o=S+f'full/{n}.jpg'
    if not(os.path.exists(o) and os.path.getsize(o)):
        u=r['url'] if r['w']<=1280 else re.sub(r'/\d+px-','/1280px-',r['thumb'])
        for t in range(5):
            try: b=urllib.request.urlopen(urllib.request.Request(u,headers={'User-Agent':'statue-check/1.0'}),timeout=90).read(); open(o,'wb').write(b); break
            except Exception as e: print(n,e,flush=True); time.sleep(int(getattr(e,'headers',{}).get('Retry-After') or 30)+3)
        time.sleep(3)
    json.dump(P,open(S+'picked.json','w'),ensure_ascii=False,indent=1); print(n,r['file'][5:60],flush=True)
