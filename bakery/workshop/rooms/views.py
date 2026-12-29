# views.py CITY id... [--d=dist] : a camera before the freest long wall of each building
import json,glob,math,sys
a=sys.argv[1:]; far=float(next((x[4:] for x in a if x.startswith('--d=')),16)); a=[x for x in a if not x.startswith('--')]; c=a[0]; want={int(x) for x in a[1:]}
D=f'/Users/OWNER/cityengine/public/cities/{c}/v3/'; I=json.load(open(D+'index.json')); o=I['origin']; T=I['tile']; kx,ky=111319.5*math.cos(math.radians(o['lat'])),111319.5
F={tuple(map(int,f.split('/')[-1][:-5].split('_'))):f for f in glob.glob(D+'*_*.json')}; C={}
def rings(t):
    if t not in F: return []
    if t not in C:
        j=json.load(open(F[t])); n=j['nodes']; ox,oy=j['tx']*T*100,j['ty']*T*100; C[t]=[]
        for x in j['buildings']:
            for y in [x]+x.get('parts',[]):
                if 'way' in y: C[t].append((abs(x['seed']),[((n[3*i]+ox)/100,(n[3*i+1]+oy)/100) for i in j['ways'][y['way']]['nodes']],y.get('h',0)))
    return C[t]
def cross(p,q,a,b):
    d=(q[0]-p[0],q[1]-p[1]); e=(b[0]-a[0],b[1]-a[1]); k=d[0]*e[1]-d[1]*e[0]
    if abs(k)<1e-9: return None
    s=((a[0]-p[0])*e[1]-(a[1]-p[1])*e[0])/k; u=((a[0]-p[0])*d[1]-(a[1]-p[1])*d[0])/k; return s if s>0 and 0<=u<=1 else None
for t in F:
    s=open(F[t]).read()
    for w in list(want):
        if str(w) not in s: continue
        mine=[r for r in rings(t) if r[0]==w]
        if not mine: continue
        want.discard(w); near=[r for i in(-1,0,1) for k in(-1,0,1) for r in rings((t[0]+i,t[1]+k))]; best=None
        for _,r,h in mine:
            if r[0]==r[-1]: r=r[:-1]
            A=sum(p[0]*q[1]-q[0]*p[1] for p,q in zip(r,r[1:]+r[:1]))
            for p,q in zip(r,r[1:]+r[:1]):
                L=math.hypot(q[0]-p[0],q[1]-p[1])
                if L<5: continue
                nx,nz=(q[1]-p[1])/L,-(q[0]-p[0])/L
                if A<0: nx,nz=-nx,-nz
                m=((p[0]+q[0])/2+nx*.3,(p[1]+q[1])/2+nz*.3); e=(m[0]+nx*40,m[1]+nz*40); free=40
                for _,R,_h in near:
                    for u,v in zip(R,R[1:]+R[:1]):
                        k=cross(m,e,u,v); free=min(free,k*40) if k is not None else free
                sc=min(free,far+4)*min(L,24)
                if best is None or sc>best[0]: best=(sc,m,nx,nz,free,L,h)
        _,m,nx,nz,free,L,h=best; brg=math.degrees(math.atan2(nx,nz))%360; d=min(far,max(6,free-2))
        print(w,f'"ll={o["lat"]+m[1]/ky:.6f},{o["lon"]+m[0]/kx:.6f} bearing={brg:.0f} dist={d:.0f} up=1.7 aim=6"',f'free {free:.0f} len {L:.0f} h {h}')
