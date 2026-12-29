# u2net on the processor, sharpened by colour: what is greener than the stone. in dir, out dir
import sys,numpy as np; from PIL import Image; from rembg import remove,new_session; from scipy import ndimage as nd
S=new_session('u2net',providers=['CPUExecutionProvider']); I,O=sys.argv[1:3]
for n in sys.argv[3:]:
    im=Image.open(f'{I}/{n}.png').convert('RGB'); im.thumbnail((1600,1600)); m=np.asarray(remove(im,session=S,only_mask=True)).astype(float)/255; a=np.asarray(im).astype(float)
    if n!='rhino':
        R,G,B=(nd.gaussian_filter(a[...,k],1.2) for k in range(3)); warm=(R-B)/(R+G+B+1); green=1/(1+np.exp((warm-np.percentile(warm,50 if n[0]!='m' else 45)*.55)*60)); dark=1/(1+np.exp((R+G+B-330)/40)); c=np.maximum(green,dark); near=nd.maximum_filter(m,31)>.35; k=(np.where(near,c,0)>.5)|(m>.93)
    else: k=m>.5
    k=nd.binary_opening(nd.binary_closing(k,iterations=3),iterations=2); L,q=nd.label(k); sz=nd.sum(k,L,range(1,q+1)); k=np.isin(L,[i+1 for i in range(q) if sz[i]>.08*max(sz)]); k=nd.binary_fill_holes(k) if n=='rhino' else k; f=nd.gaussian_filter(k.astype(float),.9)
    ys,xs=np.where(k); y0,y1,x0,x1=ys.min(),ys.max()+1,xs.min(),xs.max()+1; o=np.dstack([a,f*255]).astype('uint8')[y0:y1,x0:x1]; s=int(max(o.shape[:2])*1.1); c=Image.new('RGBA',(s,s),(255,255,255,0)); c.paste(Image.fromarray(o),((s-o.shape[1])//2,(s-o.shape[0])//2)); c.resize((1024,1024),Image.LANCZOS).save(f'{O}/{n}.png')
