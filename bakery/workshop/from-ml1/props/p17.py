import os
from PIL import Image,ImageDraw
D='/scratch/bh/props';import sys;sys.path.insert(0,D);os.chdir(D)
from common import B
N='fruitstand-pa flowerstand-pa beehive-skep wheelbarrow log-1 rock-serpentine basin-tsukubai statue-owl statue-pelican statue-eagle rockgroup-2 rockgroup-3 topiary-dino topiary-peacock sphinx statue-boar rock-mossy-2'.split();C=92
s=Image.new('RGB',((C*5+8)*2,(C+11)*9),'white');d=ImageDraw.Draw(s)
for i,n in enumerate(N):
  X=i%2*(C*5+8);Y=i//2*(C+11);d.text((X+2,Y),n+'      huny huny | trel trel',fill='black');p=f'{B}/cut/p-{n}_2.png'
  if os.path.exists(p): c=Image.open(p).convert('RGBA').resize((C,C));s.paste(c,(X,Y+11),c)
  for k,(e,a) in enumerate((('huny',180),('huny',300),('trel',180),('trel',300))):
    q=f'{D}/view/p-{n}_2-{e}/{a:03d}.png'
    if os.path.exists(q): s.paste(Image.open(q).convert('RGB').resize((C,C),Image.LANCZOS),(X+C*(k+1),Y+11))
s.save('/scratch/bh/props/p17.jpg',quality=84)
