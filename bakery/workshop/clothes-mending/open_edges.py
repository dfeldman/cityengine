import json,struct,sys,os,numpy as np
K=os.path.expanduser('~/city-store/kept/')
t=json.load(open('bakery/sources/trees/style3d-outfits@2026-12.json')) if os.path.exists('bakery/sources/trees/style3d-outfits@2026-12.json') else json.load(open([f'bakery/sources/trees/{x}' for x in os.listdir('bakery/sources/trees') if x.startswith('style3d-outfits')][0]))
F=t.get('files',t);DT={5121:np.uint8,5123:np.uint16,5125:np.uint32,5126:np.float32};N={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4}
for name in sys.argv[1:]:
    h=F[name+'.glb'];b=open(K+h[:2]+'/'+h,'rb').read();n=struct.unpack('<I',b[12:16])[0];g=json.loads(b[20:20+n]);B=b[28+n:]
    def acc(i):
        a=g['accessors'][i];v=g['bufferViews'][a['bufferView']];o=v.get('byteOffset',0)+a.get('byteOffset',0);k=N[a['type']];d=DT[a['componentType']];s=v.get('byteStride',0);w=d().itemsize*k
        if s and s!=w: return np.stack([np.frombuffer(B,d,k,o+j*s) for j in range(a['count'])])
        return np.frombuffer(B,d,k*a['count'],o).reshape(-1,k)
    P,I=[],[];off=0
    for m in g['meshes']:
        for p in m['primitives']:
            v=acc(p['attributes']['POSITION']);P.append(v);I.append(acc(p['indices']).reshape(-1,3).astype(np.int64)+off);off+=len(v)
    P=np.concatenate(P).astype(float);I=np.concatenate(I);sc=1.75/np.ptp(P,axis=0).max();P=P*sc
    for tol in (.0002,.001,.002,.004):
        _,w=np.unique(np.round(P/tol).astype(np.int64),axis=0,return_inverse=True);w=w.ravel();T=w[I];T=T[(T[:,0]!=T[:,1])&(T[:,1]!=T[:,2])&(T[:,0]!=T[:,2])]
        e=np.sort(np.concatenate([T[:,[0,1]],T[:,[1,2]],T[:,[2,0]]]),axis=1);u,c=np.unique(e,axis=0,return_counts=True)
        up=np.arange(w.max()+1)
        from collections import Counter
        Pm=np.zeros((w.max()+1,3));Pm[w]=P;L=np.linalg.norm(Pm[u[:,0]]-Pm[u[:,1]],axis=1)
        print(name[:24],'join within %.1f mm:'%(tol*1e3),len(T),'triangles; open edges %.1f m; edges of >2 sheets %.1f m'%(L[c==1].sum(),L[c>2].sum()))
