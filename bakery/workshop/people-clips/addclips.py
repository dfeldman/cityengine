# puts the clips called run* of one cast.bin into another, whose people stay as they are
import zlib,struct,sys
def rd(f): b=open(f,'rb').read(); return zlib.decompress(b[8:])
def clips(r):
    n=struct.unpack_from('<I',r,12)[0]; o=16+21*12; C=[]
    for i in range(n):
        nm=r[o:o+16].split(b'\0')[0].decode(); k,f=struct.unpack_from('<ii',r,o+16); se,st=struct.unpack_from('<ff',r,o+24); L=32+21*4*f*2+f*12+f*2; C.append((nm,k,f,se,st,r[o:o+L])); o+=L
    return C,o
a=rd('/Users/OWNER/cityengine/.claude/worktrees/port-traced/port/assets/people/cast.bin'); b=rd('new_cast.bin'); A,ea=clips(a); B,eb=clips(b)
print('joints same',a[16:268]==b[16:268],'old clips same',[x[5] for x in A if x[0][:3]!='run']==[x[5] for x in B if x[0][:3]!='run'])
R=[x for x in B if x[0].startswith('run')]
for x in R: print(x[:5], '%.2f m/s'%(x[4]/x[3]))
K=[x for x in A if not x[0].startswith('run')]+R; o=a[:12]+struct.pack('<I',len(K))+a[16:268]+b''.join(x[5] for x in K)+a[ea:]
z=zlib.compress(o,9); open('cast_run.bin','wb').write(struct.pack('<II',len(o),len(z))+z); print(len(A),len(K),len(z))
