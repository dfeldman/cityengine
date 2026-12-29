import re,sys,math,json,glob,random
c=sys.argv[1]; sys.argv=['v',c]; src=open('/private/tmp/claude-501/s/488744139080/scratchpad/rooms-agent/views.py').read().split('for t in F:')[0]; exec(src)
N=dict(enumerate(['','homes','office','school','library','theatre','hotel','museum','church','mall','store'])); by={}
for l in open(f'/private/tmp/claude-501/s/488744139080/scratchpad/rooms-agent/walls-{c}.txt'):
    m=re.match(r'W (\d+) use (\d+) (\S+) rooms (\d+) halls (\d+) of (\d+) at (\S+) (\S+) n (\S+) (\S+)',l)
    if m: g=m.groups(); by.setdefault(int(g[1]),[]).append((int(g[0]),g[2],int(g[3]),int(g[4]),int(g[5]),*map(float,g[6:])))
def roads(t):
    if t not in F: return []
    j=json.load(open(F[t])); n=j['nodes']; ox,oy=j['tx']*T*100,j['ty']*T*100; return [((n[3*i]+ox)/100,(n[3*i+1]+oy)/100) for w in j['ways'] if w.get('role')=='street' and w.get('kind',9)<=5 for i in w['nodes']]
RC={}
M=json.load(open('/private/tmp/claude-501/s/488744139080/scratchpad/rooms-agent/modelled.json')); MI=set(M[0]); MP=[((lo-o['lon'])*kx,(la-o['lat'])*ky) for la,lo in M[1]]
for u in sorted(by):
    if u in(0,): continue
    L=sorted(by[u],key=lambda q:-(min(q[3],4)*3+min(q[2],8)) if u in(5,9,10,6) else -min(q[2],9)/max(q[4],12)); out=0
    for b,st,n,h,al,x,z,nx,nz in L[:120]:
        if out>=5: break
        if u in(5,9,10) and not h: continue
        if b in MI or any(abs(x-p[0])<45 and abs(z-p[1])<45 for p in MP): continue
        t=(int(x//T),int(z//T)); near=[r for i in(-1,0,1) for k in(-1,0,1) for r in rings((t[0]+i,t[1]+k))]; m=(x+nx*.4,z+nz*.4); e=(m[0]+nx*40,m[1]+nz*40); free=40
        for _,R,_h in near:
            for p,q in zip(R,R[1:]+R[:1]):
                k=cross(m,e,p,q); free=min(free,k*40) if k is not None else free
        if free<14: continue
        if t not in RC: RC[t]=[r for i in(-1,0,1) for k in(-1,0,1) for r in roads((t[0]+i,t[1]+k))]
        rd=min((math.hypot(m[0]+nx*7-p[0],m[1]+nz*7-p[1]) for p in RC[t]),default=99)
        if rd>14: continue
        out+=1; brg=math.degrees(math.atan2(nx,nz))%360; print(N[u],b,st,f'rooms {n} halls {h} of {al} free {free:.0f} road {rd:.0f}',f'"ll={o["lat"]+z/ky:.6f},{o["lon"]+x/kx:.6f} bearing={brg:.0f} dist={min(12,free-2):.0f}"')
