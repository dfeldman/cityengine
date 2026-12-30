import json,struct,io,sys,os,math,random
from PIL import Image,ImageDraw
random.seed(1)
def load(p):
    b=open(p,'rb').read(); n=struct.unpack('<I',b[12:16])[0]; j=json.loads(b[20:20+n]); bn=b[20+n+8:]
    return j,bn
F={5120:'b',5121:'B',5122:'h',5123:'H',5125:'I',5126:'f'}; N={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4}
def acc(j,bn,i):
    a=j['accessors'][i]; v=j['bufferViews'][a['bufferView']]; t=F[a['componentType']]; c=N[a['type']]; s=struct.calcsize(t)*c
    st=v.get('byteStride') or s; o=v.get('byteOffset',0)+a.get('byteOffset',0)
    nm={'b':127,'B':255,'h':32767,'H':65535}.get(t) if a.get('normalized') else None
    u=struct.Struct('<'+t*c); r=[u.unpack_from(bn,o+k*st) for k in range(a['count'])]
    return [tuple(x/nm for x in e) for e in r] if nm else r
def mat(n):
    if 'matrix' in n: m=n['matrix']; return [[m[c*4+r] for c in range(4)] for r in range(4)]
    x,y,z,w=n.get('rotation',[0,0,0,1]); s=n.get('scale',[1,1,1]); t=n.get('translation',[0,0,0])
    R=[[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],[2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],[2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]]
    return [[R[r][c]*s[c] for c in range(3)]+[t[r]] for r in range(3)]+[[0,0,0,1]]
mul=lambda a,b:[[sum(a[r][k]*b[k][c] for k in range(4)) for c in range(4)] for r in range(4)]
def points(p,count=90000):
    j,bn=load(p); tris=[]; imgs={}
    def walk(i,M):
        n=j['nodes'][i]; M=mul(M,mat(n))
        if 'mesh' in n:
            for pr in j['meshes'][n['mesh']]['primitives']:
                A=pr['attributes']; P=[[sum(M[r][c]*v[c] for c in range(3))+M[r][3] for r in range(3)] for v in acc(j,bn,A['POSITION'])]
                I=[x[0] for x in acc(j,bn,pr['indices'])] if 'indices' in pr else range(len(P))
                UV=acc(j,bn,A['TEXCOORD_0']) if 'TEXCOORD_0' in A else None; img=None
                m=j.get('materials',[{}])[pr.get('material',0)] if j.get('materials') else {}
                bt=m.get('pbrMetallicRoughness',{}).get('baseColorTexture')
                if bt:
                    tx=j['textures'][bt['index']]; si=tx.get('source',tx.get('extensions',{}).get('EXT_texture_webp',{}).get('source'))
                    if si not in imgs:
                        v=j['bufferViews'][j['images'][si]['bufferView']]; o=v.get('byteOffset',0)
                        im=Image.open(io.BytesIO(bn[o:o+v['byteLength']])).convert('RGB'); im.thumbnail((512,512)); imgs[si]=im
                    img=imgs[si]
                for k in range(0,len(I),3):
                    ids=(I[k],I[k+1],I[k+2]); tris.append(([P[x] for x in ids],[UV[x] for x in ids] if UV else None,img))
        for c in n.get('children',[]): walk(c,M)
    E=[[float(r==c) for c in range(4)] for r in range(4)]
    for i in j['scenes'][j.get('scene',0)]['nodes']: walk(i,E)
    ar=[]
    for t,_,_ in tris:
        a,b,c=t; u=[b[i]-a[i] for i in range(3)]; v=[c[i]-a[i] for i in range(3)]
        ar.append(math.hypot(u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0]))
    out=[]
    for k in random.choices(range(len(tris)),weights=ar,k=count):
        t,uv,img=tris[k]; a,b,c=t
        r=math.sqrt(random.random()); s=random.random(); w=(1-r,r*(1-s),r*s)
        q=[w[0]*a[i]+w[1]*b[i]+w[2]*c[i] for i in range(3)]
        u=[b[i]-a[i] for i in range(3)]; v=[c[i]-a[i] for i in range(3)]
        nn=(u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0]); L=math.hypot(*nn) or 1
        col=(185,185,180)
        if img and uv:
            x=sum(w[i]*uv[i][0] for i in range(3))%1; y=sum(w[i]*uv[i][1] for i in range(3))%1
            col=img.getpixel((int(x*(img.width-1)),int(y*(img.height-1))))
        out.append((q,[x/L for x in nn],col,bool(img)))
    return out
def view(pts,front,size,turn=0):
    ang={'+z':0,'-z':180,'+x':-90,'-x':90}[front]+turn; c,s=math.cos(math.radians(ang)),math.sin(math.radians(ang))
    P=[(c*q[0]+s*q[2],q[1],-s*q[0]+c*q[2],c*n[0]+s*n[2],n[1],-s*n[0]+c*n[2],col,tx) for q,n,col,tx in pts]
    xs=[p[0] for p in P]; ys=[p[1] for p in P]; k=(size-4)/max(max(xs)-min(xs),max(ys)-min(ys))
    cx,cy=(max(xs)+min(xs))/2,(max(ys)+min(ys))/2
    im=Image.new('RGB',(size,size),(70,90,130)); px=im.load(); z={}
    for x,y,d,nx,ny,nz,col,tx in P:
        X=int(size/2+(x-cx)*k); Y=int(size/2-(y-cy)*k)
        for dx in (0,1):
            key=(min(X+dx,size-1),Y)
            if d>z.get(key,-1e9):
                z[key]=d; sh=1 if tx else .3+.7*abs(nx*.35+ny*.5+nz*.79)
                px[key]=tuple(int(v*sh) for v in col)
    return im
def source(i,R,J):
    for d in (os.path.expanduser('~/cityengine/local/incoming_assets'),):
        if i in J and os.path.exists(os.path.join(d,J[i]['file'])): return os.path.join(d,J[i]['file'])
    import glob
    for f in R[i]['files']:
        g=glob.glob(os.path.expanduser('~/assetkit/**/'+f[0]),recursive=True)
        if g: return g[0]
