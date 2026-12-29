#!/usr/bin/env python3
"""Record trailer clip candidates (tools/tour-movie/clips.json) in 16:9 and 9:16, then cut out game stalls.

    python3 tools/tour-movie/record-clips.py [--only=name,name] [--formats=landscape,portrait]

A clip already in out/reel/<name>.mp4 (landscape) or out/reel-portrait/<name>.mp4 (portrait) is skipped.
A run of STALL_RUN frames whose game time does not move (the game held for loading) is cut out into
<name>.clean.mp4, so a reel spec can point at that instead. Then a contact sheet per format is written to
out/<format>-sheet.jpg: SHEET_FRAMES frames a clip, one row a clip.
"""
import json, subprocess, sys, urllib.request
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
STALL_RUN = 10          # frozen frames in a row that count as a stall
DEFAULT_DUR = 32        # game seconds filmed
SHEET_FRAMES = 4        # frames per clip on the contact sheet
SHEET_H = 160           # px per sheet row (portrait cells are 9:16 of it, landscape 16:9)
DIRS = {'landscape': HERE / 'out' / 'reel', 'portrait': HERE / 'out' / 'reel-portrait'}

args = dict(a[2:].split('=', 1) for a in sys.argv[1:] if a.startswith('--') and '=' in a)
only = set(args['only'].split(',')) if 'only' in args else None
formats = args.get('formats', 'landscape,portrait').split(',')
clips = [c for c in json.load(open(HERE / 'clips.json'))['clips'] if not only or c['name'] in only]


def server_up():
    try: urllib.request.urlopen('http://localhost:5200/', timeout=10); return True
    except Exception: return False


FAILS = 0
MAX_FAILS = 3           # recordings in a row that fail before the batch stops (a dead server, a broken page)


def record(c, fmt):
    global FAILS
    d = DIRS[fmt]; d.mkdir(parents=True, exist_ok=True)
    out = d / f"{c['name']}.mp4"
    if out.exists():
        return out
    cmd = ['npm', 'run', '-s', 'tour-movie', '--', f"--at={c['at']}", f"--to={c['to']}", f"--city={c['city']}",
           f"--name={c['name']}", f"--duration={c.get('dur', DEFAULT_DUR)}", '--nohud', f'--out={out}']
    if fmt == 'portrait': cmd.append('--portrait')
    if c.get('set'): cmd.append(f"--set={c['set']}")
    if c.get('kmh'): cmd.append(f"--kmh={c['kmh']}")
    if not server_up():
        sys.exit('dev server on :5200 is down: start it (npm run dev) and rerun; finished clips are kept')
    print(f"== {c['name']} {fmt}", flush=True)
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    tail = [l for l in (r.stdout + r.stderr).splitlines() if any(k in l for k in ('duration reached', 'arrived', 'STALLED', 'FROZEN', 'Error', 'threw', 'route'))]
    print('   ' + '\n   '.join(tail[-4:]), flush=True)
    if out.exists():
        FAILS = 0; return out
    FAILS += 1
    print('   FAILED:\n   ' + '\n   '.join((r.stdout + r.stderr).strip().splitlines()[-6:]), flush=True)
    if FAILS >= MAX_FAILS: sys.exit(f'{FAILS} recordings in a row failed: stopping')
    return None


def unfreeze(mp4):
    """cut stalls; returns the file to use (the .clean copy, or the original if it never stalled)"""
    meta = mp4.with_suffix('.mp4.json')
    if not meta.exists(): return mp4
    fr = json.load(open(meta))['frames']
    runs, a = [], None
    for i in range(1, len(fr) + 1):
        if i < len(fr) and fr[i]['s'] == fr[i - 1]['s']:
            a = i if a is None else a
        else:
            if a is not None and i - a >= STALL_RUN: runs.append((a, i - 1))
            a = None
    if not runs: return mp4
    clean = mp4.with_suffix('.clean.mp4')
    if not clean.exists():
        expr = '+'.join(f'between(n\\,{x}\\,{y})' for x, y in runs)
        print(f'   stalls cut from {mp4.name}: {runs}', flush=True)
        subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', str(mp4), '-vf', f"select='not({expr})',setpts=N/30/TB", '-an',
                        '-c:v', 'libx264', '-crf', '18', '-preset', 'fast', str(clean)], check=True)
    return clean


def sheet(fmt, files):
    cw = round(SHEET_H * 9 / 16) if fmt == 'portrait' else round(SHEET_H * 16 / 9)
    rows = []
    tmp = DIRS[fmt] / '.sheet'; tmp.mkdir(exist_ok=True)
    for name, f in files:
        dur = float(subprocess.run(['ffprobe', '-v', 'error', '-show_entries', 'format=duration', '-of', 'csv=p=0', str(f)], capture_output=True, text=True).stdout or 0)
        if dur <= 0: continue
        row = tmp / f'{name}.jpg'
        step = dur / (SHEET_FRAMES + 1)
        subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', str(f), '-vf',
                        f"fps=1/{step:.3f},scale={cw}:{SHEET_H},tile={SHEET_FRAMES + 1}x1", '-frames:v', '1', str(row)], check=False)
        if row.exists(): rows.append(row)
    if not rows: return
    out = HERE / 'out' / f'{fmt}-sheet.jpg'
    inputs = sum((['-i', str(r)] for r in rows), [])
    stack = ['-vf', 'null'] if len(rows) == 1 else ['-filter_complex', f'vstack=inputs={len(rows)}']
    subprocess.run(['ffmpeg', '-v', 'error', '-y', *inputs, *stack, str(out)], check=False)
    print(f'sheet: {out} (rows: {", ".join(r.stem for r in rows)})')


def index(chosen):
    """out/clips.html: one row per clip, both formats' sheet rows, click to play"""
    rows = []
    for c in clips:
        cells = []
        for fmt in ('landscape', 'portrait'):
            f = chosen.get((c['name'], fmt))
            img = DIRS[fmt] / '.sheet' / f"{c['name']}.jpg"
            if f and img.exists():
                rel = lambda q: q.relative_to(HERE / 'out').as_posix()
                cells.append(f'<a href="{rel(f)}" title="play {fmt}"><img src="{rel(img)}"></a>')
            else:
                cells.append('<span class="miss">—</span>')
        note = f"<div class=n>{c['note']}</div>" if c.get('note') else ''
        rows.append(f"<tr><td><b>{c['name']}</b><br>{c['title']}<br><small>{c['city']}{' · ' + c['animals'] if c.get('animals') else ''}</small>{note}</td><td>{cells[0]}</td><td>{cells[1]}</td></tr>")
    html = f"""<!DOCTYPE html><meta charset=utf-8><title>Trailer clips</title>
<style>body{{font:14px system-ui;background:#15181c;color:#ddd;margin:20px}} td{{vertical-align:top;padding:6px;border-bottom:1px solid #333}}
td:first-child{{width:220px}} img{{height:110px;display:block}} .n{{color:#ffcc33;margin-top:6px}} .miss{{color:#666}}</style>
<h1>Trailer clips</h1><p>Click a strip to play the clip. Left: 16:9 (out/reel), right: 9:16 (out/reel-portrait).</p>
<table>{''.join(rows)}</table>"""
    (HERE / 'out' / 'clips.html').write_text(html)
    print(f"index: {HERE / 'out' / 'clips.html'}")


chosen = {}
for fmt in formats:
    files = []
    for c in clips:
        f = record(c, fmt)
        if f:
            u = unfreeze(f); files.append((c['name'], u)); chosen[(c['name'], fmt)] = u
    sheet(fmt, files)
index(chosen)
print('ALL DONE')
