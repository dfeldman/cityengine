#!/usr/bin/env python3
"""code.py: works built here without the card: Briand's wall (code) with its relief as a shallow panel from a photograph, and the star of 'Aux oubliés et oubliées !'. Writes GLBs, own-models.json, rows, credits."""
import json,math,os,io,struct,re
import sys
ML=len(sys.argv)>1      # `code.py ml1 PHOTO OUTDIR` there (numpy) writes the GLBs; here without arguments the rows, index and credits
if ML: import numpy as np
from PIL import Image,ImageFilter
P=os.path.abspath(os.path.dirname(os.path.abspath(__file__))+'/../../..'); KIT=os.path.expanduser('~/assetkit/public/img2glb/webp/'); ROWS=P+'/../public/landmarks/paris-statues.json'
W,H,PILE,RELIEF,DARK=6.4,3.0,.10,.06,.62       # metres of the face, pilasters and relief before the ground, darker for the renderer
I='briand-panneau'
if ML:
 s=1920/620; Q=[(38,68),(35,321),(590,322),(585,60)]; im=Image.open(sys.argv[2]).transform((1024,480),Image.QUAD,[v*s for p in Q for v in p],Image.BICUBIC)
 a=np.asarray(im.convert('L')).astype(float); lo=np.asarray(im.convert('L').filter(ImageFilter.GaussianBlur(40))).astype(float); g=np.asarray(Image.fromarray(np.clip((a-lo)*1.2+128,0,255).astype('uint8')).filter(ImageFilter.GaussianBlur(4))).astype(float)/255
 tex=Image.fromarray(np.clip(np.asarray(im)*DARK,0,255).astype('uint8')); B=io.BytesIO(); tex.save(B,'WEBP',quality=82); B=B.getvalue()
 def glb(path,nx,ny):
     u,v=np.meshgrid(np.linspace(0,1,nx+1),np.linspace(0,1,ny+1)); d=g[(v*479).astype(int),(u*1023).astype(int)]; e=np.minimum(np.minimum(u,1-u),np.minimum(v,1-v)); z=np.where((u<.108)|(u>.892),PILE,np.clip(d-.3,0,.4)/.4*RELIEF)*(e>1e-6)
     p=np.dstack([(u-.5)*W,(1-v)*H,z]).reshape(-1,3).astype('<f4'); q=np.dstack([u,v]).reshape(-1,2).astype('<f4'); i=np.arange(ny*(nx+1)).reshape(ny,nx+1)[:,:-1].ravel(); n=nx+1; f=np.stack([i,i+n,i+1,i+1,i+n,i+n+1],1).ravel().astype('<u4')
     dz=z.reshape(ny+1,nx+1); gx=np.gradient(dz,W/nx,axis=1); gy=-np.gradient(dz,H/ny,axis=0); N=np.dstack([-gx,-gy,np.ones_like(gx)]); N/=np.linalg.norm(N,axis=2,keepdims=True); N=N.reshape(-1,3).astype('<f4')
     bl=[p.tobytes(),N.tobytes(),q.tobytes(),f.tobytes(),B]; o=0; bv=[]; out=b''
     for b in bl: bv.append(dict(buffer=0,byteOffset=o,byteLength=len(b))); b+=b'\0'*(-len(b)%4); out+=b; o+=len(b)
     j=dict(asset=dict(version='2.0'),scene=0,scenes=[dict(nodes=[0])],nodes=[dict(mesh=0)],materials=[dict(doubleSided=True,pbrMetallicRoughness=dict(baseColorTexture=dict(index=0),metallicFactor=.1,roughnessFactor=.75))],meshes=[dict(primitives=[dict(attributes=dict(POSITION=0,NORMAL=1,TEXCOORD_0=2),indices=3,material=0)])],textures=[dict(extensions=dict(EXT_texture_webp=dict(source=0)))],images=[dict(bufferView=4,mimeType='image/webp')],extensionsUsed=['EXT_texture_webp'],buffers=[dict(byteLength=len(out))],bufferViews=bv,
       accessors=[dict(bufferView=0,componentType=5126,count=len(p),type='VEC3',min=p.min(0).tolist(),max=p.max(0).tolist()),dict(bufferView=1,componentType=5126,count=len(p),type='VEC3'),dict(bufferView=2,componentType=5126,count=len(p),type='VEC2'),dict(bufferView=3,componentType=5125,count=len(f),type='SCALAR')])
     J=json.dumps(j).encode(); J+=b' '*(-len(J)%4); open(path,'wb').write(struct.pack('<4sIIII',b'glTF',2,28+len(J)+len(out),len(J),0x4E4F534A)+J+struct.pack('<II',len(out),0x004E4942)+out)
 I='briand-panneau'; glb(f'{sys.argv[3]}/{I}.lod0.glb',112,53); glb(f'{sys.argv[3]}/{I}.lod1.glb',48,23); tex.resize((512,240)).save(sys.argv[3]+'/panel.jpg'); sys.exit()
own=json.load(open(P+'/tools/own-models.json')); own['paris'][I]=dict(front='+z',axis='y',metres=H,material='textured',lods=2,path=f'public/img2glb/webp/{I}/{I}.lod{{lod}}.glb',plinth=dict(state='none')); json.dump(own,open(P+'/tools/own-models.json','w'),ensure_ascii=False,indent=1)
st=lambda h,b,t,at,c:dict(h=round(h,3),base=[round(x,3) for x in b],top=[round(x,3) for x in t],at=[round(x,3) for x in at],colour=c); BR='#5b5f59'
wall=[st(.5,(6.9,1.3),(6.9,1.3),(0,0,0),'#b9b2a4'),st(H,(W,.5),(W,.5),(0,.5,0),BR),st(.12,(W+.15,.75),(W+.35,.95),(0,.5+H,0),BR),st(.2,(W+.5,1.1),(W+.5,1.1),(0,.62+H,0),BR),st(.35,(1.9,.6),(1.8,.55),(0,.5,.5),BR)]
# the star: horizontal slices of a five-pointed star, thick at its heart
SH,N=3.2,26; R=SH/(1+math.cos(math.pi/5)); V=[(R*(1 if k%2==0 else .42)*math.sin(k*math.pi/5),R*(1 if k%2==0 else .42)*math.cos(k*math.pi/5)) for k in range(10)]; Y0=min(v[1] for v in V); star=[]
def cut(y):
    x=sorted(a[0]+(y-a[1])/(b[1]-a[1])*(b[0]-a[0]) for a,b in zip(V,V[1:]+V[:1]) if (a[1]-y)*(b[1]-y)<0); return list(zip(x[::2],x[1::2]))
for k in range(N):
    y0,y1=Y0+SH*k/N,Y0+SH*(k+1)/N; A,C,M=cut(y0+1e-4),cut(y1-1e-4),cut((y0+y1)/2)
    for m,(l,r) in enumerate(M):
        w0=A[m][1]-A[m][0] if len(A)==len(M) else r-l; w1=C[m][1]-C[m][0] if len(C)==len(M) else r-l; t=lambda y:max(.06,.75*(1-math.hypot((l+r)/2,y)/R)); star.append(st(SH/N,(max(.02,w0),t(y0)),(max(.02,w1),t(y1)),((l+r)/2,SH*k/N,0),'#6c7075'))
la,lo=48.862685,2.31672; d=.26/111200; rows=[
 dict(id='briand-mur',name='Monument à Aristide Briand: the wall',lat=la,lon=lo,bearing=3,range=300,parts=wall,plinthColour=BR,clear=[[la,lo]],note='OSM node/3837560057; wall in code from a Commons photo; ~size (6.4 by 3 m face, judged by the seated figure)'),
 dict(id=I,name='Monument à Aristide Briand (Landowski and Bouchard, 1937): the relief',asset=I,lat=round(la+d,7),lon=lo,height=H,bearing=3,pylon=[dict(h=.5,base=[6.2,.1],top=[6.2,.1],colour='#b9b2a4')],range=300,note="shallow panel made from Commons 'Monument a Aristide Briand Paris.jpg' (CVB, CC BY 4.0); the group in front is still missing"),
 dict(id='etoile-oublies',name='Aux oublié.e.s ! (Jean-Luc Verna): star',lat=48.850752,lon=2.368287,bearing=int(os.environ.get('STAR',250)),range=300,parts=star,plinthColour='#6c7075',clear=[[48.850752,2.368287]],note='OSM node/12843775407; in code from Commons photos by Silanoc (CC BY 4.0); ~height 3.2 m; stands upright here, leans in truth')]
t=open(ROWS).read(); J=json.loads(t); ids={r['id'] for r in J}; new=[r for r in rows if r['id'] not in ids]
if new: k=t.rstrip().rindex(']'); t=t[:k].rstrip()+''.join(',\n  '+json.dumps(r,ensure_ascii=False) for r in new)+'\n]\n'; json.loads(t); open(ROWS,'w').write(t)
f=P+'/tools/statue-credits-extra.json'; ex=json.load(open(f)); ex['models'][I]=[['Monument a Aristide Briand Paris.jpg','CC BY 4.0','CVB','https://commons.wikimedia.org/wiki/File:Monument_a_Aristide_Briand_Paris.jpg']]; json.dump(ex,open(f,'w'),ensure_ascii=False,indent=1)
f=P+'/tools/not-free-models.json'; n=json.load(open(f)); n['review'][I]=dict(licence='CC BY 4.0',source=['https://commons.wikimedia.org/wiki/File:Monument_a_Aristide_Briand_Paris.jpg'],why='photo free; sculptors died 1961 and 1960, work in copyright; the owner dropped the rule'); json.dump(n,open(f,'w'),ensure_ascii=False,indent=1)
s=1920/620; print('placed',[r['id'] for r in new],len(star),'star pieces')
from PIL import Image as X
g0=Image.open(P+'/build/live/ownstat/briand-photo.png').crop([int(v*s) for v in (238,172,390,330)]); g0.resize((1000,int(1000*158/152))).save(P+'/build/live/ownstat/in/o-briand.png')
