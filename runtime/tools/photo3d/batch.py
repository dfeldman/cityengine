#!/usr/bin/env python3
"""Photo cut-outs -> 3D meshes with Trellis2, one after another, on the rented machine (or any that setup.sh prepared). Run with ext/venv/bin/python.
  batch.py --list list.txt        shapes: cut/NAME.png -> raw/NAME-SEED.glb. A line is  NAME [SEED]  ('#' = remark); the list is read again after every model, so lines may be added while it runs
  batch.py --paint                colours: clean/NAME.glb (cleaned and thinned by us, same axes as raw) + cut/NAME.png -> paint/NAME.glb
  batch.py --watch ...            do not stop at the end: wait for new lines or files (end it with: touch STOP)
  batch.py --check                loads the libraries, no model
Each result is written under a hidden name and renamed when whole, so a copy tool never takes half a file. What exists is skipped; three failures of one name and it is left out. log.txt has one line a model."""
import argparse, json, os, sys, threading, time, traceback, types
from pathlib import Path
B = Path(__file__).resolve().parent
SET = dict(l.split('=', 1) for l in (B / 'settings').read_text().split()) if (B / 'settings').exists() else {}
SHAPE = {'pipeline_type': '1024_cascade', 'gguf_quant': SET.get('QUANT', 'Q5_K_M'), 'remesh_resolution': 1024}   # what ml1 uses
PAINT = {'texture_resolution': 1024, 'texture_size': 2048}


def app():
    """The few names the generator takes from the program it was written for."""
    from abc import ABC
    class Cancelled(Exception): pass
    class Base(ABC):
        def __init__(self, model_dir, outputs_dir): self.model_dir, self.outputs_dir, self._model = Path(model_dir), Path(outputs_dir), None; self.hf_repo = 'Aero-Ex/Trellis2-GGUF'; self._params_schema = []; self.shared_model_dirs = {}
        def _check_cancelled(self, e):
            if e and e.is_set(): raise Cancelled()
        def _report(self, cb, n, text='', *a):
            if cb: cb(n, text)
        def _resolve_seed(self, p): return int(p.get('seed', 1234))
        def is_loaded(self): return self._model is not None
        def unload(self):
            import gc, torch
            self._model = None; gc.collect(); torch.cuda.empty_cache()
    def smooth(cb, a, b, label, stop, interval=3.0): stop.wait()
    m = types.ModuleType('services.generators.base'); m.BaseGenerator, m.smooth_progress, m.GenerationCancelled = Base, smooth, Cancelled
    for n in ('services', 'services.generators'): sys.modules[n] = types.ModuleType(n)
    sys.modules[m.__name__] = m; sys.path.insert(0, str(B / 'ext'))
    import generator
    return generator.Trellis2GGUFGenerator


def log(*a):
    t = time.strftime('%H:%M:%S ') + ' '.join(map(str, a)); print(t, flush=True)
    with open(B / 'log.txt', 'a') as f: f.write(t + '\n')


def jobs(a):
    if a.paint: return [(p.stem, 1234, B / 'paint' / p.name) for p in sorted((B / 'clean').glob('*.glb')) if (B / 'cut' / f'{p.stem}.png').exists()]
    o = []
    for l in open(a.list):
        w = l.split('#')[0].split()
        if w and (B / 'cut' / f'{w[0]}.png').exists(): s = int(w[1]) if len(w) > 1 else 1234; o.append((w[0], s, B / 'raw' / f'{w[0]}-{s}.glb'))
    return o


def main():
    q = argparse.ArgumentParser(); q.add_argument('--list', default=str(B / 'list.txt')); q.add_argument('--paint', action='store_true'); q.add_argument('--watch', action='store_true'); q.add_argument('--check', action='store_true'); a = q.parse_args()
    G = app()
    if a.check:
        import torch, cumesh, flex_gemm, nvdiffrast, o_voxel  # noqa
        print('card:', torch.cuda.get_device_name(0), round(torch.cuda.get_device_properties(0).total_memory / 2**30, 1), 'GB; torch', torch.__version__); return
    node = 'refine' if a.paint else 'generate'; g, bad, n = None, {}, 0; (B / 'tmp').mkdir(exist_ok=True)
    while not (B / 'STOP').exists():
        todo = [j for j in jobs(a) if not j[2].exists() and bad.get(j[2], 0) < 3]
        if not todo:
            if not a.watch: break
            time.sleep(10); continue
        name, seed, out = min(todo, key=lambda j: bad.get(j[2], 0)); t = time.time()     # one that failed goes to the back
        try:
            if g is None: h = G(B / 'models' / node, B / 'tmp'); h.load(); g = h; log('model loaded in', round(time.time() - t), 's'); t = time.time()
            p = {**(PAINT if a.paint else SHAPE), 'seed': seed}
            if a.paint: p['mesh_path'] = str(B / 'clean' / f'{name}.glb')
            r = g.generate((B / 'cut' / f'{name}.png').read_bytes(), p); part = out.with_name('.' + out.name); os.replace(r, part); os.replace(part, out); n += 1
            log('OK', out.name, round(time.time() - t), 's', out.stat().st_size // 1000, 'kB', len(todo) - 1, 'left')
        except Exception as e:
            bad[out] = bad.get(out, 0) + 1; log('FAILED', out.name, repr(e)[-300:]); traceback.print_exc()
            if 'memory' in str(e).lower() and g is not None:
                try: g.unload()
                finally: g = None
    log('BATCHDONE', n, 'made,', sum(v >= 3 for v in bad.values()), 'given up')


main()
