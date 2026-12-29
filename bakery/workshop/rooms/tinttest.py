import sys, re, numpy as np, OpenImageIO as oiio
D='/scratch/rooms-more/tint'; K=1.4
def rd(p):
    q=oiio.ImageSpec(); q.attribute('oiio:UnassociatedAlpha',1); b=oiio.ImageBuf(p,0,0,q); return b.get_pixels(oiio.FLOAT)
lin=lambda c: np.where(c<.04045,c/12.92,((c+.055)/1.055)**2.4); srgb=lambda c: np.where(c<.0031308,c*12.92,1.055*np.clip(c,0,1)**(1/2.4)-.055)
hx=lambda i: None if i<0 else lin(np.array([(i>>16)&255,(i>>8)&255,i&255])/255.)
H=lambda s: hx(int(s,16))
src=open(D+'/shop_room_look.hpp').read(); LK={}
for n in('paris','sf'):
    for l in re.search(rf'RoomLook> {n}\{{\n(.*?)\n  \}};',src,re.S).group(1).split('\n'):
        v=[float(q.rstrip('f')) for q in re.findall(r'-?\d+\.?\d*f?',l.split('//')[0])[:8]]; LK[n,l.split('// ')[1]]=v
ss=lambda a,b,x: (lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
def match(c,A,L,a,b):
    r=c/(A+.015); r=r/np.maximum(r.max(-1,keepdims=True),1e-4); return 1-ss(a,b,np.linalg.norm(r-L,axis=-1))
def tint(city,rid,wall,floor,seat,base):
    v=LK[city,rid]; Aw,Af,Ab,As=(hx(int(q)) for q in v[:4]); L0=hx(int(v[6])); a=[rd(f'{D}/{city}/{rid}_{i}.png') for i in(0,1)]; d=rd(f'{D}/{city}/{rid}_d.png'); h,w=a[0].shape[:2]
    d=d[(np.arange(h)*d.shape[0]//h)][:,(np.arange(w)*d.shape[1]//w)]; X,Y=np.meshgrid((np.arange(w)+.5)/w*2-1,1-(np.arange(h)+.5)/h*2); outs=[]
    for l in(0,1):
        z=d[...,l]; x,y=X*(1+K*z),Y*(1+K*z); c=lin(a[l][...,:3]); L=np.array(L0); L=L/L.max(); L=L*.6+np.array([1,.86,.7])*.4
        fl=(1-ss(-.96,-.92,y))*(l==0); wl=np.maximum(ss(.94,.965,abs(x)),ss(.965,.98,z))*(1-fl)*(1-ss(.93,.96,y))*(l==0); low=(1-ss(-.36,-.33,y))*(Ab is not None); m=np.ones_like(c)
        def ap(k,T,A):
            nonlocal m; m=m*(1-k[...,None])+np.clip(T/(A+.015),0,5)*k[...,None]*m
        if wall is not None: ap(wl*(1-low)*match(c,Aw,L,.35,.6),wall,Aw)
        if floor is not None: ap(fl*match(c,Af,L,.35,.6),floor,Af)
        if base is not None and Ab is not None: ap(wl*low*match(c,Ab,L,.4,.65),base,Ab)
        if seat is not None and As is not None: ap((1-fl)*(1-wl)*ss(-.92,-.88,y)*(1-ss(-.3,-.25,y))*match(c,As,L,.2,.4),seat,As)
        outs.append((np.clip(c*m,0,1),a[l][...,3]))
    o=outs[0][0]; al=outs[1][1][...,None]; return srgb(o*(1-al)+outs[1][0]*al)
R=[('paris',r) for r in('restaurant0','restaurant2','restaurant5','asian1','cafe0','boulangerie1','books1')]+[('sf','diner0')]
TH=[(None,)*4,(H('d8a83a'),H('a86a4a'),H('b01c1c'),H('5a1412')),(H('4a7a88'),H('d8d4c8'),H('d8982a'),H('24404a'))]
rows=[]
for c,r in R: rows.append(np.concatenate([tint(c,r,*t)[::2,::2] for t in TH],1))
n=len(rows)//2; im=np.concatenate([np.concatenate(rows[:n],0),np.concatenate(rows[n:],0)],1)[::1,::1]
im=im[:im.shape[0]//2*2,:im.shape[1]//2*2]; im=im
b=oiio.ImageBuf(oiio.ImageSpec(im.shape[1],im.shape[0],3,oiio.UINT8)); b.set_pixels(oiio.ROI(),np.ascontiguousarray((np.clip(im,0,1)*255).astype(np.uint8))); b.write(D+'/tint.jpg'); print(im.shape)
