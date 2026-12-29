import json,struct,sys
def pts(f):
    b=open(f,'rb').read(); n=struct.unpack('<I',b[12:16])[0]; j=json.loads(b[20:20+n]); o=28+n; r=[]
    for m in j['meshes']:
        for p in m['primitives']:
            a=j['accessors'][p['attributes']['POSITION']]; v=j['bufferViews'][a['bufferView']]; q=o+v.get('byteOffset',0)+a.get('byteOffset',0); s=v.get('byteStride',12)
            r+=[struct.unpack_from('<3f',b,q+i*s) for i in range(a['count'])]
    return r
for f in sys.argv[1:]:
    P=pts(f); lo=[min(p[i] for p in P) for i in range(3)]; hi=[max(p[i] for p in P) for i in range(3)]
    I=[p for p in P if all(abs((p[i]-lo[i])/(hi[i]-lo[i])-.5)<.35 for i in (0,2))]; h=[0]*10     # the middle: a filled box has one flat level there
    for p in I: h[min(9,int((p[1]-lo[1])/(hi[1]-lo[1])*10))]+=1
    print(f.split('/')[-2]+'/'+f.split('/')[-1],'high %.3f'%(hi[1]-lo[1]),'middle, tenths of the height:',[round(100*x/max(1,len(I))) for x in h])
