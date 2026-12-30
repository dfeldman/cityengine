"""colour-measure.py PICTURE-OR-GLOB … [-q]: brightness at 7 points of its spread (p1 … p99), saturation and contrast of the upper 64 % of each picture, and the mean of each glob; -q: the means only"""
import sys,glob,statistics as S; from PIL import Image
def load(f,box=(0,0,1,.64)):
    m=Image.open(f).convert('RGB').resize((480,300),Image.BOX); w,h=m.size; b=m.crop((int(box[0]*w),int(box[1]*h),int(box[2]*w),int(box[3]*h))).tobytes(); return [b[i:i+3] for i in range(0,len(b),3)]
def st(a):
    L=sorted(.2126*r+.7152*g+.0722*b for r,g,b in a); n=len(L); return [L[min(n-1,int(n*p/100))] for p in (1,5,25,50,75,95,99)]+[100*sum((max(p)-min(p))/max(max(p),1) for p in a)/n, S.pstdev(L)]
def reg(f,box): a=load(f,box); return [sum(p[c] for p in a)/len(a) for c in range(3)]
if __name__=='__main__':
    print('%-26s'%'','   p1   p5  p25  p50  p75  p95  p99  sat  std')
    for g in sys.argv[1:]:
        if g=='-q': continue
        R=[]
        for f in sorted(glob.glob(g)):
            r=st(load(f)); R.append(r)
            if '-q' not in sys.argv: print('%-26s'%f.split('/')[-1],''.join('%5.0f'%x for x in r))
        if R: print('%-26s'%('MEAN '+g[-14:]),''.join('%5.0f'%(sum(x)/len(x)) for x in zip(*R)))
