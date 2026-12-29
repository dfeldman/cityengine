# film.py OUT "look args" [dt=.14] [frac=.3 width of a cut as a share of the picture] [n=8] [hfrac=.9] : n frames one after another by the same still camera, side by side
import subprocess,sys
from PIL import Image
O='/private/tmp/claude-501/s/488744139080/scratchpad/riders2/'; out,look=sys.argv[1:3]; k=dict(a.split('=') for a in sys.argv[3:]); dt=float(k.get('dt',.14)); n=int(k.get('n',8)); fr=float(k.get('frac',.3)); hf=float(k.get('hfrac',.9)); lead=float(k.get('lead',.6)); cx=float(k.get('cx',.5))
R='/scratch/ce/game/people/film'; subprocess.run(['ssh','-n','-o','BatchMode=yes','ml1.internal',f'mkdir -p {R}; rm -f {R}/*'])
a=[O+'l','do']+(['look '+look] if look!='-' else [])+[f'wait {lead}']
for i in range(n): a+= [f'shot {R}/{i}.png',f'wait {dt}']
r=subprocess.run(a,capture_output=True,text=True); subprocess.run(['rsync','-a','--delete',f'ml1.internal:{R}/',O+'film/'])
ims=[Image.open(f'{O}film/{i}.png').convert('RGB') for i in range(n)]; W,H=ims[0].size; w,h=int(W*fr),int(H*hf); S=Image.new('RGB',(w*n,h))
for i,m in enumerate(ims): x=int(W*cx-w/2); S.paste(m.crop((x,(H-h)//2,x+w,(H-h)//2+h)),(i*w,0))
S=S.resize((1600,int(1600*h/(w*n))),Image.LANCZOS); S.save(out,quality=88); print(S.size, r.stdout[-200:] if r.returncode else 'ok')
