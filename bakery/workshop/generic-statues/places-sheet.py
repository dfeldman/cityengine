# before2/after2 (11 views, 2 a row) -> genstat-places.jpg: 8 statue places + 3 fountains, before left, after right. usage: python3 places-sheet.py AFTER   (needs PIL: run on ml1)
import sys; from PIL import Image,ImageDraw
A=Image.open(sys.argv[1]);B=Image.open('before2-full.jpg'); w,h=600,375; T=['stele, place de l\'Alma','bust, Strindberg','the same, other side','Summer','Winter','stacked blocks','girl reading','lion','fountain, bowls','fountain, figure','fountain, jet']
s=Image.new('RGB',(1200,6*194),'white'); d=ImageDraw.Draw(s)
for i,t in enumerate(T):
    for k,I in enumerate((B,A)): c=I.crop((i%2*w,i//2*h,i%2*w+w,i//2*h+h)).resize((298,186)); s.paste(c,(i%2*600+k*299,i//2*194))
    d.rectangle((i%2*600,i//2*194,i%2*600+190,i//2*194+12),fill='white'); d.text((i%2*600+3,i//2*194),t+': before, after',fill='black')
s.save('genstat-places.jpg',quality=84); print(s.size)
