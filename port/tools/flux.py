#!/usr/bin/env python3
"""flux.py — pictures from FLUX.2 klein 4B on the rented machine, for every helper (ml1's card stays free). Same workflow and settings as ml1's hub: 4 steps, cfg 1, euler.
  python3 tools/flux.py --prompts FILE.jsonl --out DIR     one line a picture: {"name": "x", "prompt": "…", "width": 1024, "height": 1024, "seed": 100}
  python3 tools/flux.py --status | --stop                  --stop closes the picture server (only when nobody's picture is waiting)
DIR/name.png; finished ones are skipped, so just call it again after a failure. It starts the server and the tunnel by itself. Several callers share the queue in turns.
It never touches a game: when the card is too full it waits, and when the queue is empty it gives the card's memory back."""
import argparse, copy, json, os, socket, subprocess, sys, time, urllib.error, urllib.parse, urllib.request
PORT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
WHO, SSHP = open(f'{PORT}/build/live/rent').read().split()     # the same file as ml1-live.py: who@where port
FAR = 8188; DIR = '/root/flux'
AHEAD = 2            # pictures of one caller in the queue at once: others get their turn between them
FREE_MB = 2600       # graphics memory that must be free before the first picture
ROOM_GB = 1.2        # the picture server leaves so much of the card alone, for the games beside it
LOOK_S = 60; HOLD_S = 90; REST_S = 300     # every LOOK_S: does a game wait for the card? Then no new pictures for HOLD_S at most, and not again for REST_S
WAIT_S = 1800        # so long it waits for room on the card
ONE_S = 600          # so long without any finished picture: something is wrong
SSH = ['ssh', '-o', 'BatchMode=yes', '-o', 'ConnectTimeout=15', '-o', 'ServerAliveInterval=15', '-p', SSHP]
WF = json.load(open(f'{PORT}/tools/flux-klein.json'))
FREE = {'unload_models': True, 'free_memory': True}
START = f'''exec 9>{DIR}/start.lock; flock 9; ss -ltn | grep -q "127.0.0.1:{FAR} " || {{ cd {DIR}/app; setsid nohup ../venv/bin/python main.py --listen 127.0.0.1 --port {FAR} --vram-headroom {ROOM_GB} --disable-api-nodes > {DIR}/server.log 2>&1 < /dev/null 9>&- & }}
for i in $(seq 90); do ss -ltn | grep -q "127.0.0.1:{FAR} " && exit 0; sleep 1; done; tail -5 {DIR}/server.log; exit 1'''


def far(c):
    r = subprocess.run([*SSH, WHO, c], capture_output=True, text=True)
    if r.returncode: sys.exit(f'flux: the rented machine says: {(r.stdout + r.stderr)[-600:]}')
    return r.stdout.strip()


def tunnel():
    with socket.socket() as s: s.bind(('127.0.0.1', 0)); n = s.getsockname()[1]
    t = subprocess.Popen([*SSH, '-o', 'ExitOnForwardFailure=yes', '-N', '-L', f'127.0.0.1:{n}:127.0.0.1:{FAR}', WHO], stdin=subprocess.DEVNULL, stderr=subprocess.PIPE)
    for _ in range(60):
        if t.poll() is not None: sys.exit('flux: no tunnel: ' + t.stderr.read().decode()[-300:])
        try: urllib.request.urlopen(f'http://127.0.0.1:{n}/queue', timeout=5).read(); return t, f'http://127.0.0.1:{n}'
        except OSError: time.sleep(.5)
    t.terminate(); sys.exit('flux: the picture server does not answer (server.log in /root/flux)')


def ask(url, body=None):
    r = urllib.request.Request(url, None if body is None else json.dumps(body).encode(), {'Content-Type': 'application/json'})
    for n in range(4):
        try: return urllib.request.urlopen(r, timeout=60).read()
        except urllib.error.HTTPError as e: sys.exit(f'flux: refused: {e.read().decode()[:500]}')
        except OSError as e:
            if n == 3 or body and 'prompt' in body: raise      # (a picture is never queued twice)
            time.sleep(2)


def waiting(u): q = json.loads(ask(u + '/queue')); return len(q['queue_running']) + len(q['queue_pending'])
def room(): return int(far('nvidia-smi --query-gpu=memory.free --format=csv,noheader,nounits').split()[0])


def games_wait(): return int(far('ls /scratch/ce/game/line 2>/dev/null | wc -l')) > 0


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--prompts'); p.add_argument('--out'); p.add_argument('--status', action='store_true'); p.add_argument('--stop', action='store_true'); a = p.parse_args()
    if a.status or a.stop:
        up = far(f'ss -ltn | grep -c "127.0.0.1:{FAR} " || true') != '0'; print('server', 'up' if up else 'down', '·', room(), 'MB of the card free')
        if up:
            t, u = tunnel(); n = waiting(u); t.terminate(); print(n, 'pictures waiting')
            if a.stop and not n: far(f"kill $(ss -ltnp | grep '127.0.0.1:{FAR} ' | grep -o 'pid=[0-9]*' | head -1 | cut -c5-)"); print('stopped')
        return
    if not (a.prompts and a.out): p.error('--prompts FILE.jsonl --out DIR')
    os.makedirs(a.out, exist_ok=True); todo = []; seen = set()
    for n, l in enumerate(open(a.prompts), 1):
        if not l.strip(): continue
        try: j = json.loads(l); name = str(j['name']); j['prompt'] = j['prompt'].strip()
        except (ValueError, KeyError, AttributeError) as e: sys.exit(f'flux: {a.prompts} line {n}: {e!r}')
        if name in seen or '/' in name or name.startswith('.') or not j['prompt']: sys.exit(f'flux: line {n}: name used twice, not a plain file name, or no prompt: {name}')
        seen.add(name); j['name'] = name
        for k in ('width', 'height'): j[k] = max(256, min(2048, int(j.get(k, 1024)) // 16 * 16))
        j['seed'] = int(j.get('seed', 100)); f = f'{a.out}/{name}.png'
        if not os.path.exists(f): todo.append(j)
    print(f'{len(seen)} pictures, {len(todo)} to make', flush=True)
    if not todo: return
    far(START); t, u = tunnel(); mine = {}; bad = []; made = 0; t0 = last = time.time()
    try:
        told = False
        while not waiting(u) and (r := room()) < FREE_MB:       # (when pictures are running, the server holds its share already)
            if time.time() - t0 > WAIT_S: sys.exit(f'flux: the games fill the card ({r} MB free); try again later')
            if not told: print(f'the games fill the card ({r} MB free): waiting', flush=True); told = True
            time.sleep(15)
        t0 = last = time.time()
        look = time.time() + LOOK_S; hold = 0
        while todo or mine:
            if hold and not mine:                               # a game's turn: the card back, then on
                if not waiting(u): ask(u + '/free', FREE)
                print('a game waits for the card: a short stop', flush=True)
                while time.time() < hold and games_wait(): time.sleep(10)
                hold = 0; last = time.time(); look = last + REST_S
            if not hold and todo and time.time() > look:
                look = time.time() + LOOK_S
                if games_wait() and room() < FREE_MB: hold = time.time() + HOLD_S
            while todo and not hold and len(mine) < AHEAD:
                j = todo.pop(0); g = copy.deepcopy(WF['graph'])
                for k, v in (('prompt', j['prompt']), ('width', j['width']), ('height', j['height']), ('width2', j['width']), ('height2', j['height']), ('steps', 4), ('seed', j['seed'])): n, f = WF['inputs'][k]; g[n]['inputs'][f] = v
                mine[json.loads(ask(u + '/prompt', {'prompt': g, 'client_id': 'flux.py'}))['prompt_id']] = j
            time.sleep(.7)
            for i, j in list(mine.items()):
                h = json.loads(ask(f'{u}/history/{i}')).get(i)
                if not h: continue
                del mine[i]; pics = [x for o in h.get('outputs', {}).values() for x in o.get('images', [])]
                if not pics:
                    why = [m[1].get('exception_message', '') for m in h.get('status', {}).get('messages', []) if m[0] == 'execution_error']; bad.append(j['name']); print('FAILED', j['name'], (why or ['no picture'])[0][:300], flush=True); last = time.time(); continue
                b = ask(u + '/view?' + urllib.parse.urlencode({k: pics[0][k] for k in ('filename', 'subfolder', 'type')})); f = f"{a.out}/{j['name']}.png"
                if b[:4] != b'\x89PNG': bad.append(j['name']); print('FAILED', j['name'], 'not a picture', flush=True); continue
                open(f + '.part', 'wb').write(b); os.replace(f + '.part', f); made += 1; print(f"{j['name']}  {time.time() - last:.1f} s", flush=True); last = time.time()
            if time.time() - last > ONE_S and waiting(u) <= len(mine): sys.exit(f'flux: nothing finished for {ONE_S} s; look at {DIR}/server.log')
    finally:
        try:
            if mine: ask(u + '/queue', {'delete': list(mine)})       # (an interrupted caller takes its pictures out of the queue)
            if not waiting(u): ask(u + '/free', FREE)      # the card back to the games
        except (OSError, SystemExit): pass
        t.terminate()
    print(f'{made} made in {time.time() - t0:.0f} s, {len(bad)} failed' + (': ' + ' '.join(bad) if bad else ''))
    if bad: sys.exit(1)


if __name__ == '__main__': main()
