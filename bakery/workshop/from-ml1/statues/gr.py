import numpy as np; from PIL import Image,ImageDraw; from rembg import remove,new_session
im=Image.open('gen/in/gramme.png').convert('RGB'); w,h=im.size; m=np.asarray(remove(im,session=new_session('isnet-general-use',providers=['CPUExecutionProvider']),only_mask=True))
pts=[(250,640),(262,612),(292,603),(312,608),(316,634),(376,636),(377,657),(340,660),(326,690),(330,722),(314,728),(300,712),(262,726),(258,718),(270,690),(270,668),(250,664)]
p=Image.new('L',(w,h),0); ImageDraw.Draw(p).polygon([(((x-220)/216-.04)/.92*w,(y-420)/361/.99*h) for x,y in pts],fill=255)
o=im.convert('RGBA'); o.putalpha(Image.fromarray(np.maximum(m,np.asarray(p)))); o=o.crop(o.getchannel('A').point(lambda v:255*(v>128)).getbbox()); s=int(max(o.size)*1.1); r=Image.new('RGBA',(s,s),(255,255,255,0)); r.paste(o,((s-o.width)//2,(s-o.height)//2)); r.resize((1024,1024),Image.LANCZOS).save('cut/h-gramme.png')
s=Image.new('RGB',(400,400),(255,0,200)); z=Image.open('cut/h-gramme.png').resize((400,400)); s.paste(z,(0,0),z); s.save('gen/g.jpg')
