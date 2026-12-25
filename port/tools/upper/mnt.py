# mnt.py LIDS.txt OUTDIR : the lidar ground tiles round the lids as raw floats (the builder has no PIL)
import sys,os,math; from PIL import Image
C='../tools/cache/ign-mnt/'; done=set(); coarse=set()
for l in open(sys.argv[1]):
    if not l.startswith('LID'): continue
    p=l.split(); la,lo=map(float,p[2].split(',')); r=(float(p[4])+30)/111000
    for a in(-r,0,r):
        for b in(-1.5*r,0,1.5*r):
            n='%.2f_%.2f'%(math.floor((la+a)*100+1e-9)/100,math.floor((lo+b)*100+1e-9)/100)
            if n in done: continue
            f=next((s for s in('@1024','@512','') if os.path.exists(C+n+s+'.tif')),None); done.add(n)
            if f is None: print('no lidar',n); continue
            if f=='': coarse.add(n)
            im=Image.open(C+n+f+'.tif').convert('F'); open(sys.argv[2]+'/'+n+'.%d.f32'%im.size[0],'wb').write(im.tobytes())
print(len(done),'tiles, only coarse:',sorted(coarse))
