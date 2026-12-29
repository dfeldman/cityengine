"""shoot.py CITY NAME day|night VIEWSFILE [--build] [--keep] [--w=1400] [--bake]: opens the game on ml1 (waits in the queue), one sheet NAME.jpg, closes the game. Log: NAME.txt. Deletes nothing."""
import subprocess, sys
S = '/Users/OWNER/cityengine/.claude/worktrees/port-traced/port/build/live/rooms-tools'; PORT = '/Users/OWNER/cityengine/.claude/worktrees/port-traced/port'
a = [x for x in sys.argv[1:] if not x.startswith('--')]; opt = [x for x in sys.argv[1:] if x.startswith('--')]
city, name, time, views = a; w = next((x for x in opt if x.startswith('--w=')), '--w=1400')
log = open(f'{S}/{name}.txt', 'w')
def live(*c, quiet=False):
    r = subprocess.run([sys.executable, 'tools/ml1-live.py', *c, '--at=rooms'], cwd=PORT, capture_output=True, text=True); t = (r.stdout + r.stderr).strip()
    if not quiet: log.write(t[-1500:] + '\n'); log.flush()
    return r.returncode, t
start = ['start', city, '--view=1', 'GP_SHOPDEBUG=1', f'GP_TIME={time}'] + ([] if '--build' in opt else ['--no-build'])
if live(*start)[0] == 0:
    if '--bake' in opt: live('shaders')
    live('shot', f'{S}/{name}.jpg', *[l.strip() for l in open(views) if l.strip()], w)
    log.write('\n'.join(l[:200] for l in live('log', quiet=True)[1].splitlines() if 'MB on' in l or '[rooms]' in l) + '\n')
    if '--keep' not in opt: live('stop')
log.write('DONE\n'); log.close()
