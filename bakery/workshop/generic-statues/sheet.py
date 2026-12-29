# the pieces from four sides (front, left, back, right), software drawn -> build/live/genstat.jpg
import json,struct,os,sys,numpy as np; from PIL import Image,ImageDraw
K=os.path.expanduser('~/assetkit/public/img2glb/webp/'); M=json.load(open('assets/statue-models-generic.json'))['models']; S=72; H=112; C=4
sh=Image.new('RGB',(C*(4*S+12),((len(M)+C-1)//C)*(H+12)),'#dfe3e6'); d=ImageDraw.Draw(sh)
for n,i in enumerate(M):
    b=open(f'{K}{i}/{i}.lod0.glb','rb').read(); L=struct.unpack('<I',b[12:16])[0]; j=json.loads(b[20:20+L]); B=b[28+L:]; V=[];F=[];o=0
    def acc(a):
        a=j['accessors'][a]; v=j['bufferViews'][a['bufferView']]; t={5126:'<f4',5125:'<u4',5123:'<u2',5122:'<i2',5121:'u1',5120:'i1'}[a['componentType']]; c={'SCALAR':1,'VEC2':2,'VEC3':3}[a['type']]; s=v.get('byteStride') or np.dtype(t).itemsize*c; off=v.get('byteOffset',0)+a.get('byteOffset',0)
        return np.array([np.frombuffer(B,t,c,off+k*s) for k in range(a['count'])]) if s!=np.dtype(t).itemsize*c else np.frombuffer(B,t,a['count']*c,off).reshape(-1,c)
    for m in j['meshes']:
        for p in m['primitives']: v=acc(p['attributes']['POSITION']).astype(float); f=acc(p['indices']).reshape(-1,3).astype(int)+o; o+=len(v); V.append(v); F.append(f)
    V=np.vstack(V); F=np.vstack(F); s=min((H-6)/np.ptp(V[:,1]),(S-4)/max(np.ptp(V[:,0]),np.ptp(V[:,2]))); X=n%C*(4*S+12); Y=n//C*(H+12)
    for q,a in enumerate((0,90,180,270)):
        r=np.radians(a); x=V[:,0]*np.cos(r)-V[:,2]*np.sin(r); z=V[:,0]*np.sin(r)+V[:,2]*np.cos(r); P=np.stack([x,V[:,1],z],1)[F]; N=np.cross(P[:,1]-P[:,0],P[:,2]-P[:,0]); N/=np.linalg.norm(N,axis=1)[:,None]+1e-12; ok=N[:,2]>0; P=P[ok]; N=N[ok]; g=np.clip(.22+.75*np.clip(N@np.array([-.45,.6,.66]),0,1),0,1); y0=V[:,1].min()
        for k in np.argsort(P[:,:,2].mean(1)): d.polygon([(X+q*S+S/2+u*s,Y+H-2-(w-y0)*s) for u,w,_ in P[k]],fill=(int(g[k]*225),int(g[k]*215),int(g[k]*195)))
    d.text((X+2,Y+H-2),i[3:],fill='black')
sh.save('build/live/genstat.jpg',quality=82); print(sh.size)
