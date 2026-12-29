import sys; sys.path.insert(0,'/home/OWNER/assetkit/tools/img2glb')
from pathlib import Path
from lib.cutout import cutout
B=Path('/scratch/bh')
for n in sys.argv[1:]: print(n,cutout(B/'mir'/f'{n}.jpg',B/'cut'/f'{n}.png',B/'mir'/f'{n}_p.jpg'))
