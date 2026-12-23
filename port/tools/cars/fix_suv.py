"""The SUV's (body 8) skin was painted black, so bake_cars found no coloured paint in it: here its paint is what is glossy (roughness code low) and near black; its shade is the panel's own over the usual one."""
import sys
from PIL import Image
f=sys.argv[1]; im=Image.open(f).convert('RGBA'); px=list(im.getdata())
is_=[4<p[3]<25 and sum(p[:3])<210 for p in px]; lum=sorted(sum(p[:3])/3 for p,m in zip(px,is_) if m and sum(p[:3])>24); v=lum[len(lum)//2] if lum else 20
def q(p):
    s=int(min(1.25,(sum(p[:3])/3/v))**.4*190); return (s,s,s,255)
im.putdata([q(p) if m else p for p,m in zip(px,is_)]); print('paint',round(sum(is_)/len(px),3),'median',v); im.save(f,quality=90,method=6,exact=True)
