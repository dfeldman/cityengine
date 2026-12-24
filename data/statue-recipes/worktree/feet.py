# feet.py NAME...: the footprint (lowest 12 cm) and the whole of a finished solid, turned and scaled, in metres; run on ml1 with numpy
import json,struct,sys,numpy as np
for n in sys.argv[1:]:
    s=json.load(open(f'/scratch/bh/mk/{n}.json'))[0]['parts'][0]; b=open(f'/scratch/bh/raw/{n}-solid.glb','rb').read(); L=struct.unpack('<I',b[12:16])[0]; j=json.loads(b[20:20+L])
    a=j['accessors'][j['meshes'][0]['primitives'][0]['attributes']['POSITION']]; v=j['bufferViews'][a['bufferView']]; p=np.frombuffer(b,'<f4',a['count']*3,28+L+v.get('byteOffset',0)).reshape(-1,3); q=np.stack([-p[:,0],p[:,2],p[:,1]],1)
    lo,hi=q.min(0),q.max(0); q=(q-[(lo[0]+hi[0])/2,hi[1],lo[2]])*s['h']/(hi[2]-lo[2]); f=q[q[:,2]<.12]; l,h=f.min(0),f.max(0); print(n,'foot w %.2f d %.2f at %.2f %.2f; whole w %.2f d %.2f'%(h[0]-l[0],h[1]-l[1],(l[0]+h[0])/2,(l[1]+h[1])/2,np.ptp(q[:,0]),np.ptp(q[:,1])))
