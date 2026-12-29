import os,sys
from PIL import Image,ImageDraw
D='/scratch/bh/food';N='macarons cookies dimsum oysters pita tacos breadbowl sushi escargots seafood-tower lobster'.split();C=110
s=Image.new('RGB',(C*9+10,(C+11)*4),'white');d=ImageDraw.Draw(s)
for i,n in enumerate(N):
  X=i%3*(C*3+5);Y=i//3*(C+11);p=f'{D}/cut/p-{n}.png';d.text((X+2,Y),n,fill='black')
  if os.path.exists(p): c=Image.open(p).convert('RGBA').resize((C,C));s.paste(c,(X,Y+11),c)
  for v in (0,1):
    q=f'{D}/look/{n}-{v}.png'
    if os.path.exists(q): s.paste(Image.open(q).convert('RGB').resize((C,C),Image.LANCZOS),(X+C*(v+1),Y+11))
s.save('/scratch/bh/food/s11.jpg',quality=85)
