#!/usr/bin/env python3
"""pack.py (on the Mac, light): out/part-NAME/*.lod0..2.glb (fit.py, painted.py) -> ../public/props/NAME.glb with meshes LOD0..2 (feet on 0, middle on the axis, true metres), pictures beside it, index.json. Prints the cost."""
import json, os, struct, io, sys
from PIL import Image
H=os.path.dirname(os.path.abspath(__file__)); O=os.path.abspath(H+'/../../../../public/props'); os.makedirs(O,exist_ok=True)
X={l.split('|')[0]:l.rstrip('\n').split('|') for l in open(H+'/list.txt') if l[0] not in '#\n'}
KIND={'rock':'rock','statue':'figure','tortoise':'figure','sundial':'figure','birdbath':'figure','lantern':'figure','stump':'figure','bench':'bench','drinking':'tap','fountain':'figure','crate':'crate','sack':'crate','flowers':'flowers','lamphead':'lamp','season':'figure','faun':'figure','bust':'figure','topiary':'figure','stool':'figure','log':'bench','pedestal':'base','fruitstand':'crate','flowerstand':'flowers','barrel':'pot','basket':'crate'}
KIND1={'sphinx':'figure','beehive-skep':'figure','wheelbarrow':'figure','urn-stone-lid':'figure','barrel-full':'pot','basket-wicker':'pot'}
# seen in the game's light on the sheet of 24 Dec (props2.jpg): what was too red, too white or too yellow; a factor on the baked picture (sRGB), by material of list.txt, then by name
TINT={'limestone':(.80,.78,.72),'marble':(.86,.85,.82),'bronze':(.52,.62,.60),'mossy':(.66,.68,.58),'redwood':(.62,.80,.86),'chert':(.62,.80,.86),'driftwood':(.78,.72,.64),'terracotta':(.86,.90,.92),'sandstone':(.80,.78,.74),'picture':(.86,.86,.84)}
TINT1={'stump-redwood':(.50,.72,.82),'rock-chert':(1.45,2.0,2.2)}
def tinted(n,im):
    k=TINT1.get(n) or TINT.get(X[n][5]); return im if not k else im.convert('RGB').point([min(255,int(v*q+.5)) for q in k for v in range(256)])
PX=(256,128,64); CT={5120:'b',5121:'B',5122:'h',5123:'H',5125:'I',5126:'f'}; NC={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4}
def load(p):
    d=open(p,'rb').read(); n=struct.unpack('<I',d[12:16])[0]; j=json.loads(d[20:20+n]); b=d[28+n:]
    def acc(i):
        a=j['accessors'][i]; v=j['bufferViews'][a['bufferView']]; c=NC[a['type']]; t=CT[a['componentType']]; s=struct.calcsize('<'+t*c); st=v.get('byteStride',s); o=v.get('byteOffset',0)+a.get('byteOffset',0)
        return [struct.unpack_from('<'+t*c,b,o+k*st) for k in range(a['count'])]
    P=[];N=[];U=[];I=[]; pic=None; col=[1,1,1,1]
    for nd in j['nodes']:
        if 'mesh' not in nd: continue
        assert not any(k in nd for k in('matrix',)) , p
        q=nd.get('rotation',[0,0,0,1]); s=nd.get('scale',[1,1,1]); t=nd.get('translation',[0,0,0])
        def rot(v):
            x,y,z,w=q; a=(y*v[2]-z*v[1],z*v[0]-x*v[2],x*v[1]-y*v[0]); a=[2*k for k in a]; c=(y*a[2]-z*a[1],z*a[0]-x*a[2],x*a[1]-y*a[0]); return tuple(v[k]+w*a[k]+c[k] for k in range(3))
        for pr in j['meshes'][nd['mesh']]['primitives']:
            at=pr['attributes']; k0=len(P); P+=[tuple(rot([v[k]*s[k] for k in range(3)])[k]+t[k] for k in range(3)) for v in acc(at['POSITION'])]; N+=[rot(v) for v in acc(at['NORMAL'])]; U+=acc(at['TEXCOORD_0']); I+=[k0+v[0] for v in acc(pr['indices'])]
            pb=j['materials'][pr['material']].get('pbrMetallicRoughness',{}); col=pb.get('baseColorFactor',col)
            if 'baseColorTexture' in pb and pic is None:
                im=j['images'][j['textures'][pb['baseColorTexture']['index']]['source']]; v=j['bufferViews'][im['bufferView']]; o=v.get('byteOffset',0); pic=Image.open(io.BytesIO(b[o:o+v['byteLength']])).convert('RGB')
    return P,N,U,I,pic
rows=[]; tot=[0,0]; bad=[]
for d in sorted(os.listdir(H+'/out')):
    n=d[5:]; 
    if n in ('lion-mask','rock-mossy-2','flowerstand-pa','beehive-skep','wheelbarrow','rockgroup-3') or d[:5]!='part-' or n not in X or len([f for f in os.listdir(f'{H}/out/{d}') if f.endswith('.glb')])<3: continue
    L=[load(f'{H}/out/{d}/{d}.lod{k}.glb') for k in range(3)]; h=float(X[n][3]); P=L[0][0]; lo=[min(p[k] for p in P) for k in range(3)]; hi=[max(p[k] for p in P) for k in range(3)]; s=h/(hi[1]-lo[1]); cx=(lo[0]+hi[0])/2; cz=(lo[2]+hi[2])/2
    if any(q[4] is None for q in L): bad.append(n); continue
    B=bytearray(); V=[]; A=[]; M=[]; im=[]; r=0
    def view(b,**k):
        while len(B)%4: B.append(0)
        V.append(dict(buffer=0,byteOffset=len(B),byteLength=len(b))); B.extend(b); A.append(dict(bufferView=len(V)-1,**k)); return len(A)-1
    for k,(p,nn,u,i,pic) in enumerate(L):
        p=[((a-cx)*s,(b-lo[1])*s,(c-cz)*s) for a,b,c in p]; r=max(r,max((a*a+c*c)**.5 for a,_,c in p)); f=f'{n}-{k}.jpg'; tinted(n,pic.resize((PX[k],PX[k]),Image.LANCZOS)).save(f'{O}/{f}',quality=88); im.append(dict(uri=f))
        fl=lambda q:struct.pack(f'<{len(q)*len(q[0])}f',*[c for v in q for c in v])
        M.append(dict(name=f'LOD{k}',primitives=[dict(attributes=dict(POSITION=view(fl(p),componentType=5126,count=len(p),type='VEC3',min=[min(v[a] for v in p) for a in range(3)],max=[max(v[a] for v in p) for a in range(3)]),NORMAL=view(fl(nn),componentType=5126,count=len(p),type='VEC3'),TEXCOORD_0=view(fl(u),componentType=5126,count=len(p),type='VEC2')),indices=view(struct.pack(f'<{len(i)}H',*i),componentType=5123,count=len(i),type='SCALAR'),material=k)]))
        c=len(p)*40+len(i)*4+PX[k]**2*4*4/3; tot[0]+=c; tot[1]+=c if k==2 else 0
    while len(B)%4: B.append(0)
    j=json.dumps(dict(asset=dict(version='2.0',generator='FLUX.2 klein + Hunyuan 2.1 / Trellis 2, props/pack.py'),scene=0,scenes=[dict(nodes=[0,1,2])],nodes=[dict(mesh=k,name=f'LOD{k}') for k in range(3)],meshes=M,materials=[dict(pbrMetallicRoughness=dict(baseColorTexture=dict(index=k),metallicFactor=0,roughnessFactor=.85)) for k in range(3)],textures=[dict(source=k) for k in range(3)],images=im,accessors=A,bufferViews=V,buffers=[dict(byteLength=len(B))])).encode(); j+=b' '*(-len(j)%4)
    open(f'{O}/prop-{n}.glb','wb').write(b'glTF'+struct.pack('<II',2,28+len(j)+len(B))+struct.pack('<I',len(j))+b'JSON'+j+struct.pack('<I',len(B))+b'BIN\0'+bytes(B))
    fl=X[n][6]; rows.append(dict(file=f'prop-{n}.glb',kind=KIND1.get(n) or KIND.get(n.split('-')[0].replace('rockgroup','rock'),'pot'),city={'pa':'pa','sf':'sf'}.get(X[n][1],''),top=h,radius=round(r,3),pics=[f'{n}-{k}.jpg' for k in range(3)],open='o' in fl and not n.startswith(('birdbath','fountain')),tris=[len(q[3])//3 for q in L]))
json.dump(dict(note='props made by us (FLUX.2 klein pictures, Hunyuan 2.1 / Trellis 2 shapes); written by runtime/build/live/props/pack.py',props=rows),open(O+'/index.json','w'),indent=0)
print(len(rows),'props; MB in memory, all levels %.1f, thinnest only %.2f (computed: 40 B a vertex, RGBA pictures with mipmaps); no picture:'%(tot[0]/1e6,tot[1]/1e6),bad); print(max(r['radius'] for r in rows), [(r['file'][5:-4],r['radius'],r['tris'][0]) for r in rows if r['radius']>1.1 or r['tris'][0]>1500])
