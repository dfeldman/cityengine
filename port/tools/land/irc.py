# colour-infrared aerial of the Paris box, 2 m a pixel, in 8 x 4 pieces (IGN BD ORTHO IRC, Licence Ouverte)
import math,os,subprocess,sys
from concurrent.futures import ThreadPoolExecutor
la0,lo0=48.8605,2.332; KZ=math.pi/180*6378137; KX=KZ*math.cos(math.radians(la0)); X0,X1,Z0,Z1=-19000,10300,-7900,4175; NX,NZ=8,4; W,H=1832,1510
os.makedirs('irc',exist_ok=True)
def one(q):
    i,j=q; a=lo0+(X0+(X1-X0)*i/NX)/KX; b=lo0+(X0+(X1-X0)*(i+1)/NX)/KX; c=la0+(Z0+(Z1-Z0)*j/NZ)/KZ; d=la0+(Z0+(Z1-Z0)*(j+1)/NZ)/KZ; f=f'irc/{i}_{j}.jpg'
    u=f'https://data.geopf.fr/wms-r?SERVICE=WMS&VERSION=1.3.0&REQUEST=GetMap&LAYERS=ORTHOIMAGERY.ORTHOPHOTOS.IRC&STYLES=&CRS=CRS:84&BBOX={a:.7f},{c:.7f},{b:.7f},{d:.7f}&WIDTH={W}&HEIGHT={H}&FORMAT=image/jpeg'
    for t in range(3):
        subprocess.run(['curl','-sS','-m','90','-o',f,u]); 
        if os.path.exists(f) and open(f,'rb').read(2)==b'\xff\xd8': return f,os.path.getsize(f)
    return f,open(f,'rb').read(300)
print(*ThreadPoolExecutor(4).map(one,[(i,j) for i in range(NX) for j in range(NZ)]),sep='\n')
