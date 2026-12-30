# u2net / isnet cut-outs on the processor -> 1024 square RGBA. in out names
import sys,numpy as np; from PIL import Image; from rembg import remove,new_session; from scipy import ndimage as nd
S=new_session(sys.argv[3],providers=['CPUExecutionProvider'])
for n in sys.argv[4:]:
    im=Image.open(f'{sys.argv[1]}/{n}.png').convert('RGB'); m=np.asarray(remove(im,session=S,only_mask=True,post_process_mask=False)).astype(float)/255; k=m>.5; L,q=nd.label(k); sz=nd.sum(k,L,range(1,q+1)); k=np.isin(L,[i+1 for i in range(q) if sz[i]>.05*max(sz)]); f=np.minimum(m*1.0,nd.gaussian_filter(k.astype(float),1)); f=np.clip((f-.25)*2,0,1)
    ys,xs=np.where(k); y0,y1,x0,x1=ys.min(),ys.max()+1,xs.min(),xs.max()+1; o=np.dstack([np.asarray(im).astype(float),f*255]).astype('uint8')[y0:y1,x0:x1]; s=int(max(o.shape[:2])*1.1); c=Image.new('RGBA',(s,s),(255,255,255,0)); c.paste(Image.fromarray(o),((s-o.shape[1])//2,(s-o.shape[0])//2)); c.resize((1024,1024),Image.LANCZOS).save(f'{sys.argv[2]}/{n}.png')
