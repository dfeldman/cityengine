if 'nostart' not in sys.argv:
    r=L('start','paris-centre','--on=rent','--size=1200x750','GP_DEBUG=1',t=2400); print(r[-500:],flush=True)
    if 'open after' not in r: sys.exit(1)
L('go','48.8603,2.3326','--wait=10')
X='x=44 z=-22'
film('run',X+' car=29 bearing=90 dist=6.5 up=1.1 aim=.9 fov=32'); film('run2',X+' car=29 bearing=270 dist=6.5 up=1.1 aim=.9 fov=32')
film('walk',X+' car=23 bearing=90 dist=6 up=1.2 aim=.9 fov=34',dt=.18)
COURTS=[('tt','48.86353,2.37138'),('petanque','48.86096,2.37255'),('rugby','48.81979,2.33103')]
for lab,ll in COURTS:
    L('go',ll,'--wait=14'); L('do','wait 5'); print(lab,L('shot',f'{S}/c_{lab}.jpg',f'll={ll} bearing=60 dist=14 up=4 aim=.8',f'll={ll} bearing=200 dist=11 up=2.5 aim=.8','--w=1200','--settle=2')[-160:].replace('\n',' '),flush=True)
import re
L('go','48.8463,2.3335','--wait=14'); L('do','wait 5'); g=re.findall(r'COURT (\w+) x=(\S+) z=(\S+) heading=\S+ len=(\S+)',L('log')); print('courts',sorted(set(g))[:40],flush=True)
for sp in ('basketball','tennis'):
    h=[q for q in dict.fromkeys(g) if q[0]==sp][-1:]
    if h: print(sp,L('shot',f'{S}/c_{sp}.jpg',f'x={h[0][1]} z={h[0][2]} bearing=60 dist=16 up=5 aim=.8',f'x={h[0][1]} z={h[0][2]} bearing=200 dist=12 up=2.5 aim=.8','--w=1200','--settle=2')[-160:].replace('\n',' '),flush=True)
print([l for l in L('log').splitlines() if 'COURTPLANTS' in l][-12:]); print(L('log')[-300:]); 
