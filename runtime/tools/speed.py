#!/usr/bin/env python3
"""speed.py — how long a frame takes at places that stand still, the city there fully loaded; on Metal the GPU's time pass by pass (engine/src/window.inl "bench").

  python3 runtime/tools/speed.py paris-centre NAME [--only=eiffel,pont] [--n=200] [--size=1512x982] [--build=…/build/traced] [--env=GP_TIME=night] [--keep] [--q.…=…]     opens a game, measures, closes it
  python3 runtime/tools/speed.py paris-centre NAME --at=OPEN …      in a game that is open (tools/live.py start … --at=OPEN)
Leaves build/speed/NAME-<place>.png (look at them: an empty picture is fast) and adds lines to build/speed/NAME.txt. One game at a time, or the numbers lie."""
import os, re, subprocess, sys
PORT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); OUT = f'{PORT}/build/speed'; os.makedirs(OUT, exist_ok=True)
PLACES = {'paris-centre': {
  'street':  'll=48.8519,2.3398 bearing=80 dist=30 up=1.8 aim=4',        # boulevard Saint-Germain
  'concorde':'ll=48.8656,2.3212 bearing=200 dist=90 up=1.8 aim=8',
  'eiffel':  'll=48.8584,2.2945 bearing=135 dist=330 up=1.8 aim=60',      # from the Champ de Mars
  'pont':    'll=48.8640,2.3136 bearing=0 dist=110 up=9 aim=6',           # pont Alexandre III, from the right bank
  'garden':  'll=48.8462,2.3371 bearing=160 dist=70 up=1.8 aim=4',        # the Luxembourg
  'river':   'll=48.8530,2.3499 bearing=215 dist=130 up=4 aim=15'},       # Notre-Dame across the water
 'san-francisco': {
  'street':  'll=37.7880,-122.4075 bearing=180 dist=60 up=1.8 aim=5',     # Union Square
  'market':  'll=37.7955,-122.3937 bearing=235 dist=220 up=1.8 aim=20',   # the Ferry Building down Market Street
  'ladies':  'll=37.7762,-122.4328 bearing=265 dist=60 up=2 aim=8',
  'bridge':  'll=37.8199,-122.4783 bearing=185 dist=500 up=6 aim=50',
  'park':    'll=37.7715,-122.4687 bearing=30 dist=80 up=1.8 aim=5',
  'hill':    'll=37.8021,-122.4187 bearing=90 dist=70 up=2 aim=2'}}       # Lombard Street
a = [x for x in sys.argv[1:] if not x.startswith('--')]; opt = dict((x[2:] + '=').split('=', 1) for x in sys.argv[1:] if x.startswith('--')); opt = {k: v[:-1] if v.endswith('=') else v for k, v in opt.items()}
if len(a) < 2: sys.exit(__doc__)
city, name = a[:2]; at = opt.get('at', 'speed'); own = 'at' not in opt; size = opt.get('size', '1512x982'); log = f'{PORT}/build/live/{at}/log'
def live(*x):
    r = subprocess.run([sys.executable, f'{PORT}/tools/live.py', *x, f'--at={at}'], capture_output=True, text=True)
    if r.returncode: sys.exit(r.stdout + r.stderr)
    return r.stdout
if own: live('start', city, *([opt['env']] if 'env' in opt else []), f'--size={size}', f'--build={opt.get("build", PORT + "/build/traced")}', *[f'--{k}={v}' for k, v in opt.items() if k.startswith('q.')])
try:
    for p, v in PLACES[city].items():
        if 'only' in opt and p not in opt['only'].split(','): continue
        if 'nogo' not in opt: live('go', re.search(r'll=(\S+)', v)[1], '--wait=3')
        live('shot', f'{OUT}/{name}-{p}.jpg', v, '--arrive=4', '--w=700')
        live('do', f'bench {opt.get("n", 200)} {p}')
        l = [x for x in open(log, errors='replace').read().splitlines() if x.startswith('BENCH')][-1]; print(f'{name:10} {l[6:]}', flush=True); open(f'{OUT}/{name}.txt', 'a').write(l + '\n')
finally:
    if own and 'keep' not in opt: live('stop')
