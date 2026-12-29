import os, subprocess, time
B = '/scratch/bh'; D = B + '/props'; BUSY = '/scratch/ce/game/gpu-busy'; MINE = 'props: FLUX pictures, then Modly models (statues first), /scratch/bh/props/log.txt'
STOP = D + '/stop'; OFF_WAIT = 300     # s the card must be off before it is taken back
KEYS = 'name city kind h tris material flags what'.split()
def items(only=None):
    r = [dict(zip(KEYS, l.strip().split('|'))) for l in open(D + '/list.txt') if l.strip() and l[0] != '#']
    return [x for x in r if not only or x['name'] in only]
def mode(): return subprocess.run(['mlmode', 'current'], capture_output=True, text=True).stdout.strip()
def busy():
    try: return open(BUSY).read().strip()
    except FileNotFoundError: return ''
def claim():
    try: fd = os.open(BUSY, os.O_CREAT | os.O_EXCL | os.O_WRONLY); os.write(fd, (MINE + '\n').encode()); os.close(fd); return True
    except FileExistsError: return busy() == MINE
def hold(want):
    """returns when the card is ours in the mode we want; gives way to anybody else (the owner switching modes, another gpu-busy)"""
    off = 0
    while True:
        if os.path.exists(STOP): print('STOP file, ending', flush=True); raise SystemExit(0)
        m = mode(); b = busy()
        if b == MINE and m == want: return
        if b in ('', MINE) and m == 'off':
            off += 30
            if off >= OFF_WAIT and claim(): print('card taken again for', want, time.strftime('%H:%M'), flush=True); subprocess.run(['mlmode', want], stdout=subprocess.DEVNULL); continue
        else: off = 0
        time.sleep(30)
