# front.py CITY "lat,lon" [street] [r]  or  bREF : buildings near a point with their street-facing edges
import json,sys,math
R='/Users/OWNER/cityengine/public/cities/'
class C:
    def __init__(s,c):
        s.p=R+c+'/v3/'; s.i=json.load(open(s.p+'index.json')); s.o=s.i['origin']; s.N=s.i['dict']['names']; s.T={}
        s.kx=111320*math.cos(math.radians(s.o['lat'])); s.kz=110990 if c[0]=='s' else 111210
        s.kz=111320
    def loc(s,la,lo): return (lo-s.o['lon'])*s.kx, (la-s.o["lat"])*s.kz
    def ll(s,x,z): return s.o["lat"]+z/s.kz, s.o['lon']+x/s.kx
    def tile(s,tx,tz):
        if (tx,tz) not in s.T:
            try: d=json.load(open(s.p+f'{tx}_{tz}.json'))
            except OSError: s.T[tx,tz]=([],[]); return s.T[tx,tz]
            n=d['nodes']; P=lambda k:(tx*200+n[k*3]/100,tz*200+n[k*3+1]/100)
            W=d['ways']; B=[]; E=[]
            for b in d['buildings']:
                if 'way' in b: B.append((b,[P(k) for k in W[b['way']]['nodes']]))
            for w in W:
                if w.get('role')=='street': E.append((s.N[w['name']] if w.get('name') is not None and w['name']>=0 else '',w.get('kind'),w.get('width',0)/100,[P(k) for k in w['nodes']]))
            s.T[tx,tz]=(B,E)
        return s.T[tx,tz]
    def around(s,x,z,k):
        B=[];E=[]
        for dx in range(-1,2):
            for dz in range(-1,2):
                b,e=s.tile(math.floor(x/200)+dx,math.floor(z/200)+dz); B+=b;E+=e
        return B if k==0 else E
def segd(p,a,b):
    vx,vz=b[0]-a[0],b[1]-a[1]; L=vx*vx+vz*vz or 1; t=max(0,min(1,((p[0]-a[0])*vx+(p[1]-a[1])*vz)/L)); q=(a[0]+vx*t,a[1]+vz*t); return math.hypot(p[0]-q[0],p[1]-q[1]),q
def inside(p,r):
    c=False
    for i in range(len(r)):
        a,b=r[i-1],r[i]
        if (a[1]>p[1])!=(b[1]>p[1]) and p[0]<(b[0]-a[0])*(p[1]-a[1])/(b[1]-a[1])+a[0]: c=not c
    return c
def fronts(c,ring,E,street=None,minL=2.5):
    if ring[0]==ring[-1]: ring=ring[:-1]
    # merge collinear
    r=[]; n=len(ring)
    for i in range(n):
        a,b,d=ring[i-1],ring[i],ring[(i+1)%n]
        cr=(b[0]-a[0])*(d[1]-b[1])-(b[1]-a[1])*(d[0]-b[0]); l=(math.hypot(b[0]-a[0],b[1]-a[1])*math.hypot(d[0]-b[0],d[1]-b[1])) or 1
        if abs(cr/l)>0.06: r.append(b)
    out=[]; n=len(r)
    for i in range(n):
        a,b=r[i],r[(i+1)%n]; L=math.hypot(b[0]-a[0],b[1]-a[1])
        if L<minL: continue
        m=((a[0]+b[0])/2,(a[1]+b[1])/2); nx,nz=(b[1]-a[1])/L,-(b[0]-a[0])/L
        if inside((m[0]+nx*.3,m[1]+nz*.3),r): nx,nz=-nx,-nz
        best=None
        for nm,k,w,pl in E:
            if street and street.lower() not in nm.lower(): continue
            for u,v in zip(pl,pl[1:]):
                d,q=segd(m,u,v); 
                if d<60:
                    f=((q[0]-m[0])*nx+(q[1]-m[1])*nz)/(d or 1)
                    if f>0.7 and (best is None or d<best[0]): best=(d,nm)
        if best: out.append((L,m,(nx,nz),a,b,best))
    return sorted(out,key=lambda o:o[5][0]-o[0]*.2)
def comp(n): return math.degrees(math.atan2(n[0],n[1]))%360
if __name__=='__main__':
    c=C(sys.argv[1])
    for q in sys.argv[2:]:
        parts=q.split('|'); la,lo=map(float,parts[0].split(',')); st=parts[1] if len(parts)>1 and parts[1] else None; rad=float(parts[2]) if len(parts)>2 else 14
        x,z=c.loc(la,lo); B=c.around(x,z,0);E=c.around(x,z,1)
        print('##',q)
        near=[]
        for b,r in B:
            d=0 if inside((x,z),r) else min(segd((x,z),r[i-1],r[i])[0] for i in range(len(r)))
            if d<rad: near.append((d,b,r))
        near.sort(key=lambda t:t[0])
        for d,b,r in near[:4]:
            fs=fronts(c,r,E,st)[:3]
            print(f"  {b['ref']} {b.get('kind')} {c.N[b['name']] if isinstance(b.get('name'),int) and b['name']>=0 else ''} d{d:.0f} h{b.get('h',0)/100}", ' ; '.join('L%.1f mid %.5f,%.5f face%.0f->%s %.0fm'%(f[0],*c.ll(*f[1]),comp(f[2]),f[5][1],f[5][0]) for f in fs))
