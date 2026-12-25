# upper.py — the ground beside lids at its true level: measures, makes, decides. Run by make.sh on the builder in W=work folder. Dumps: <id>.<state>.txt, pits <id>.<state>.log. States a: no cure, b: smooth lid only, c: with the rim
import sys,os,math,struct,collections,array,glob,pickle
W=os.environ.get('W','.')+'/'; NEAR=28; DRAG=.10; STEEP=.9; MOAT=2; C={}
def mnt(la,lo):
    n='%.2f_%.2f'%(math.floor(la*100+1e-9)/100,math.floor(lo*100+1e-9)/100)
    if n not in C:
        f=glob.glob(W+'mnt/'+n+'.*.f32'); C[n]=None
        if f: a=array.array('f'); N=int(f[0].split('.')[-2]); a.frombytes(open(f[0],'rb').read()); C[n]=(N,a,float(n.split('_')[0]),float(n.split('_')[1]))
    if not C[n]: return None
    N,px,a,b=C[n]; u=(lo-b)*100*N-.5; v=(a+.01-la)*100*N-.5; i=min(max(int(u),0),N-2); j=min(max(int(v),0),N-2); u=min(max(u-i,0),1); v=min(max(v-j,0),1); q=j*N+i
    return (px[q]*(1-u)+px[q+1]*u)*(1-v)+(px[q+N]*(1-u)+px[q+N+1]*u)*v-32.94
def fine(l): return all(not glob.glob(W+'mnt/%.2f_%.2f.256.f32'%(math.floor(a*100+1e-9)/100,math.floor(b*100+1e-9)/100)) for a,b in [l['ll']])
def lids():
    o=[]
    for l in open(W+'lids.txt'):
        if l.startswith('LID'): p=l.split(); q=l.rstrip('\n').split('|'); o.append(dict(id=p[1],ll=tuple(map(float,p[2].split(','))),r=float(p[4]),m2=float(p[6]),name=q[1],up=q[2],lo=q[3]))
    return o
def read(i,s):      # (la,lo,heightAt,raw,floors,lid,low)
    G={}
    for l in open(W+'%s.%s.txt'%(i,s)):
        p=l.split(); f=[(float(q.split(':',1)[0]),q.split(':',1)[1]) for q in p[7:] if ':' in q]; low=f.pop()[0]; G[int(p[0]),int(p[1])]=(float(p[2]),float(p[3]),float(p[4]),float(p[5]),f,float(p[6]),low)
    return G
def pits(i,s):
    q=pitlist(i,s); return len(q),sum(x[2] for x in q)
def pitlist(i,s): return [(*map(float,l.split()[1].split(',')),float(l.split()[2])) for l in open(W+'%s.%s.log'%(i,s)) if l.startswith('PIT ')]
def stepat(G,Z):
    T={k:next((q[0] for q in G[k][4] if not q[1].startswith(NO)),-99) for k in Z if k in G}; c=collections.Counter()
    for k in T:
        for d in((1,0),(0,1)):
            o=(k[0]+d[0],k[1]+d[1])
            if o in T and abs(T[k]-T[o])>.25: c[k[0]//6,k[1]//6]+=1
    return c
def trim(i,out,base,s,Z,where):      # the cells that did harm are taken out again: within 3 m of a changed lower road, a new pit, a new step
    X=read(i,base); Y=read(i,s); bad=set(where); P=pitlist(i,base); a,b=stepat(X,Z),stepat(Y,Z)
    for q in pitlist(i,s):
        o=[x[2] for x in P if abs(x[0]-q[0])*111e3<3 and abs(x[1]-q[1])*73e3<3]
        if not o or q[2]>max(o)+1: k=min(Y,key=lambda k:abs(Y[k][0]-q[0])*1.52+abs(Y[k][1]-q[1])); bad.add(k)
    for k,n in b.items():
        if n>a[k]+2: bad.add((k[0]*6+3,k[1]*6+3))
    g={(k[0]//6,k[1]//6) for k in bad}; g={(a+x,b+y) for a,b in g for x in(-1,0,1) for y in(-1,0,1)}; return {k:v for k,v in out.items() if (k[0]//6,k[1]//6) not in g}
NO=('bldg','build','decks')
def square(G):
    M={k:mnt(v[0],v[1]) for k,v in G.items()}; ring=[k for k,v in G.items() if v[5]>-50]; LO=sorted(G[k][5] for k in ring)[len(ring)//2]-2.3; sq={(k[0]//4,k[1]//4) for k in ring}; w=set()
    for a,b in sq:
        for i in range(-7,8):
            for j in range(-7,8): w.add((a+i,b+j))
    return M,{k for k in G if (k[0]//4,k[1]//4) in w and all((M.get((k[0]+i,k[1]+j)) or -9)>max(LO,M[k]-.8) for i in(-4,0,4) for j in(-4,0,4))}
def measure(i,s,Z,A=None):
    G=read(i,s); T={k:next((q[0] for q in G[k][4] if not q[1].startswith(NO)),-99) for k in Z if k in G}; n=[0,0,0]
    for k in T:
        for d in((1,0),(0,1)):
            o=(k[0]+d[0],k[1]+d[1])
            if o in T: h=abs(T[k]-T[o]); n[0]+=h>.25; n[1]+=h>.5; n[2]+=h>1
    r=dict(steps=n,pits=pits(i,s),low=0,ch=0,bare=0,where=[])
    for k,v in (A or G).items():
        if v[6]<-50: continue
        r['low']+=1; top=lambda x:max((q for q in x[4] if abs(q[0]-v[6])<.6),default=(-99,'')); f,fn=top(v)      # what one sees and rides on down there; the ground buried under the paving does not count
        if A and k in G:
            B=G[k][4]; d=abs(top(G[k])[0]-f) if f>-99 else 0; bare=fn.endswith('road:grass') and d<.25; r['bare']+=d>.06 and bare; c=(d>.06 and not bare) or any(v[6]+.15<q[0]<v[6]+2.4 and not any(abs(o[0]-q[0])<.3 for o in v[4]) for q in B) or (abs(v[2]-v[6])<1 and abs(G[k][2]-v[2])>.06)
            if c: r['ch']+=1; r['where'].append(k)
    return G,r
def worse(a,b):     # why b may not replace a
    w=[]
    if any(y>x+2 for x,y in zip(a['steps'],b['steps'])): w.append('steps')
    if b['pits'][0]>a['pits'][0] or b['pits'][1]>a['pits'][1]+1: w.append('pits')
    if b['ch']: w.append('lower road %d'%b['ch'])
    return w
def gen(G,M):
    ring={k for k,v in G.items() if v[5]>-50}; D={k:0 for k in ring}; q=collections.deque(ring); N4=((1,0),(-1,0),(0,1),(0,-1))
    while q:
        k=q.popleft()
        if D[k]>=NEAR: continue
        for d in N4:
            n=(k[0]+d[0],k[1]+d[1])
            if n in G and n not in D: D[n]=D[k]+1; q.append(n)
    band=[k for k in D if D[k]>0]; flat={k:min(M.get((k[0]+a,k[1]+b),M[k]) for a in(-3,0,3) for b in(-3,0,3))>M[k]-STEEP for k in band}; S=collections.defaultdict(list)
    for k,v in G.items():
        if k not in ring and abs(v[3]-M[k])<.8: S[k[0]//20,k[1]//20].append(v[3]-M[k])
    med={k:sorted(v)[int(len(v)*.6)] for k,v in S.items() if len(v)>40}
    def ref(k):
        a,b=k[0]//20,k[1]//20; v=[med[a+i,b+j] for i in(-1,0,1) for j in(-1,0,1) if (a+i,b+j) in med]; return sorted(v)[len(v)//2] if v else .1
    lw={k for k,v in G.items() if v[6]>-50 or any(q[1].startswith(('road/','flatroad')) and q[0]<M[k]-2 for q in v[4])}
    low={(k[0]+a,k[1]+b) for k in lw for a in range(-MOAT,MOAT+1) for b in range(-MOAT,MOAT+1)}      # the values reach half a cell and a mesh edge on: keep off
    un={k for k in band if flat[k] and k not in low and G[k][3]<M[k]+ref(k)-DRAG}; seen=set(); q=collections.deque(k for k in un if D[k]<=3); seen.update(q)
    while q:
        k=q.popleft()
        for d in N4:
            n=(k[0]+d[0],k[1]+d[1])
            if n in un and n not in seen: seen.add(n); q.append(n)
    un=seen; val={k:ref(k) for k in un}
    def fixed(n):
        if n in ring: return G[n][5]-.1-M[n]
        if n in D and not flat.get(n,True): return None
        return G[n][3]-M[n] if n in G and n not in low else None
    nb={k:[(k[0]+a,k[1]+b) for a,b in N4] for k in un}; fx={n:fixed(n) for k in un for n in nb[k] if n not in un}
    for it in range(250):
        for k in un:
            v=[val[n] if n in un else fx[n] for n in nb[k]]; v=[x for x in v if x is not None and abs(x)<1.6]
            if v: val[k]=sum(v)/len(v)
    out={k:M[k]+val[k] for k in un}
    for k in ring:
        if k not in low and any((k[0]+a,k[1]+b) in un for a in(-1,0,1) for b in(-1,0,1)): out[k]=G[k][5]-.1
    return out
def write(p,out,rough):
    rows=[]; bake=os.environ.get('BAKE','').encode()
    for k in sorted(out,key=lambda k:(k[1],k[0])):
        if rows and rows[-1][1]==k[1] and rows[-1][0]+len(rows[-1][2])==k[0]: rows[-1][2].append(out[k])
        else: rows.append([k[0],k[1],[out[k]]])
    open(p,'wb').write(b'UPG2'+struct.pack('<I',len(bake))+bake+struct.pack('<I',len(rough))+struct.pack('<%dd'%len(rough),*map(float,rough))+struct.pack('<I',len(rows))+b''.join(struct.pack('<iiI',x,z,len(v))+struct.pack('<%dh'%len(v),*[round(h*100) for h in v]) for x,z,v in rows))
f=lambda r:'%d/%d/%d %d:%.0f'%(*r['steps'],*r['pits'])+(' ch%d/%d'%(r['ch'],r['low']))+(' bare%d'%r['bare'] if r['bare'] else '')
if sys.argv[1]=='trial':        # smoothing judged, the rim made
    i=sys.argv[2]; A=read(i,'a'); M,Z=square(A); _,a=measure(i,'a',Z); B,b=measure(i,'b',Z,A); w=worse(a,b); rough=bool(w); L=[l for l in lids() if l['id']==i][0]; out=gen(A if rough else B,M) if fine(L) else {}
    write(W+i+'.bin',out,[i] if rough else []); pickle.dump((a,b,w,out,rough),open(W+i+'.pk','wb'))
if sys.argv[1]=='judge':
    i=sys.argv[2]; a,b,w,out,rough=pickle.load(open(W+i+'.pk','rb')); A=read(i,'a'); M,Z=square(A); _,c=measure(i,'c',Z,A); base=a if rough else b; wc=[] if out else ['no cells' if fine([l for l in lids() if l['id']==i][0]) else 'no fine lidar']; wc=list(dict.fromkeys(wc+worse(a,c)+worse(base,c)))
    if out and wc and int(os.environ.get('TRY','0'))<4:
        o2=trim(i,out,'a' if rough else 'b','c',Z,c['where'])
        if o2 and len(o2)<len(out): write(W+i+'.bin',o2,[i] if rough else []); pickle.dump((a,b,w,o2,rough),open(W+i+'.pk','wb')); sys.exit(5)
    where=['%.6f,%.6f'%A[k][:2] for k in c['where'][:2]]; pickle.dump((a,b,w,out,rough,c,wc,len(Z)),open(W+i+'.pk2','wb')); print(i[-2:],'a',f(a),'| b',f(b),w,'| c',f(c),wc,len(out),where)
if sys.argv[1]=='final':        # only what is on; OFF=ids: switched off by eye
    seen=[tuple(map(float,x.split()[0].split(','))) for x in open(os.path.dirname(os.path.abspath(__file__))+'/off.txt') if x.strip()]; out={}; rough=[]; t=open(W+'table.txt','w'); eye=os.environ.get('OFF','').split()
    for l in lids():
        i=l['id']
        if not os.path.exists(W+i+'.pk2'): print('missing',i); continue
        a,b,w,o,r,c,wc,n=pickle.load(open(W+i+'.pk2','rb'))
        if i[-2:] in eye or any(math.hypot((q[0]-l['ll'][0])*111e3,(q[1]-l['ll'][1])*73e3)<40 for q in seen): wc=wc+['by hand or a neighbour']; w=w+['by hand or a neighbour']; r=True
        if not wc: out.update(o)
        if r: rough.append(i)
        t.write('%s | %.6f,%.6f %s | %d | %s | %s | %s | %s | %s\n'%(i[-2:],*l['ll'],l['name'],l['m2'],f(a),f(b),f(c),'off: '+', '.join(w) if r else 'on','off: '+', '.join(wc) if wc else 'on, %d cells'%len(o)))
    write(W+'final.bin',out,rough); print(len(out),'cells, rough',len(rough))
if sys.argv[1]=='check':        # the shipped file against no cure
    i=sys.argv[2]; A=read(i,'a'); M,Z=square(A); _,a=measure(i,'a',Z); _,d=measure(i,'d',Z,A); w=worse(a,d); print(i[-2:],'a',f(a),'| d',f(d),'WORSE '+','.join(w) if w else 'ok')
if sys.argv[1]=='harm':         # places that got worse through a neighbour: the neighbours to switch off
    L=lids(); bad=[l.split()[0] for l in open(W+'check.txt') if 'WORSE' in l]; o=set(os.environ.get('OFF','').split())
    for l in L:
        for m in L:
            if m['id'][-2:] in bad and l is not m and math.hypot((l['ll'][0]-m['ll'][0])*111e3,(l['ll'][1]-m['ll'][1])*73e3)<l['r']+m['r']+30: o.add(l['id'][-2:])
    print(*sorted(o))
