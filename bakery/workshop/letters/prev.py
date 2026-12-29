import struct,sys
from PIL import Image,ImageDraw
D=open('build/live/letters/prev.bin','rb').read(); i=0; T=[]; S=(300,230); B=S[0]*S[1]*3
while i<len(D):
    nm=D[i:i+64].split(b'\0')[0].decode('utf8','ignore'); n=struct.unpack_from('i',D,i+64)[0]; I=Image.frombytes('RGB',S,D[i+68:i+68+B]); i+=68+B
    if len(sys.argv)>2 and not any(q.lower() in nm.lower() for q in sys.argv[2:]): continue
    ImageDraw.Draw(I).text((3,2),nm.encode('ascii','replace').decode()+f' {n}',fill='black'); T.append(I)
C=6; O=Image.new('RGB',(S[0]*C,S[1]*((len(T)+C-1)//C)))
for k,t in enumerate(T): O.paste(t,(k%C*S[0],k//C*S[1]))
O.save(sys.argv[1],quality=82); print(len(T),O.size)
