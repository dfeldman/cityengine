"""Golden for runtime/geo/treekit: runs assetkit's pure-Python treekit geometry path (no Blender; `bpy` is stubbed here, not in
assetkit) and dumps meshes for the C++ test. Needs numpy: run with Blender's bundled python (never starts Blender):

  /Applications/Blender.app/Contents/Resources/5.2/python/bin/python3.13 runtime/golden/treekit.py [detail|all|both]

detail -> runtime/golden/out/treekit/<id>.json + .bin   full meshes (3 LODs, bark + leaves) for ~24 trees
all    -> runtime/golden/out/treekit/all.json           per-tree stats (tris per LOD, bounds, node/leaf counts) for every library tree
Each case also carries the shipped GLB / index.json it corresponds to, quantified (same generator run, no re-bake needed).
"""
import importlib.util, json, math, struct, sys, time, types
from pathlib import Path
import numpy as np

AK = Path('/Users/dfeldman/assetkit')
CE = Path('/Users/dfeldman/cityengine')
sys.path.insert(0, str(AK / 'tools'))
bpy = types.ModuleType('bpy'); bpy.types = types.SimpleNamespace(Image=object, Material=object, Object=object, Node=object, NodeTree=object)
sys.modules['bpy'] = bpy
from treekit import genkit, glbtools  # noqa: E402
from treekit.genkit import Generator, apply_overrides, resolve_relative, load_species  # noqa: E402
from treekit.tree import build_tree, assemble  # noqa: E402
from treekit.budget import fit_budget  # noqa: E402
from treekit.lod import apply_lod, derive_lod  # noqa: E402

spec_ = importlib.util.spec_from_file_location('sf_gen', CE / 'tools/sftrees/gen.py')
sf = importlib.util.module_from_spec(spec_); spec_.loader.exec_module(sf)

OUT = Path(__file__).resolve().parent / 'out' / 'treekit'
OUT.mkdir(parents=True, exist_ok=True)
GENS = {  # key -> (Generator, species loader, shipped index.json, shipped dir, library files)
    'decid': (Generator('d', AK / 'tools/deciduousgen', Path('.'), Path('.')), genkit.load_species, AK / 'public/trees', [AK / 'tools/deciduousgen/library.json']),
    'conifer': (Generator('c', AK / 'tools/conifergen', Path('.'), Path('.')), genkit.load_species, AK / 'public/trees', [AK / 'tools/conifergen/library.json']),
    'bush': (Generator('b', AK / 'tools/bushgen', Path('.'), Path('.')), genkit.load_species, AK / 'public/plants', [AK / 'tools/bushgen/library.json']),
    'sf': (Generator('s', CE / 'tools/sftrees', Path('.'), Path('.')), sf.load_species, CE / 'public/sftrees',
           [CE / 'tools/sftrees/library.json', CE / 'tools/sftrees/library-monterey.json']),
}
_shipped = {}
def shipped(key):
    d = GENS[key][2]
    if d not in _shipped:
        p = d / 'index.json'
        _shipped[d] = {t['file']: t for t in json.loads(p.read_text())['trees']} if p.exists() else {}
    return _shipped[d]


def build(key, species, seed, sets, nlods=3):
    gen, loader, _, _ = GENS[key]
    spec = resolve_relative(apply_overrides(loader(gen, species), list(sets)))
    tree = build_tree(spec, seed)
    lo, hi = spec.get('budget', [2000, 5000])
    lod0 = fit_budget(tree, lo, hi, 0.0 if not tree.leaves else float(spec.get('leaf_share', 0.55)))
    lods = []
    for k in range(nlods):
        lod = derive_lod(tree, k, lod0)
        apply_lod(tree, lod)
        bark, leaves = assemble(tree, lod.radial_scale, lod.ring_stride)
        lods.append((lod, bark, leaves))
    return spec, tree, lods


def lod_json(l):
    return dict(branch_keep=l.branch_keep, leaf_keep=l.leaf_keep, grow=l.grow, radial_scale=l.radial_scale, ring_stride=l.ring_stride, drop_levels=l.drop_levels)


def bounds(lods):
    pts = np.vstack([lods[0][1].merged()[0], lods[0][2].merged()[0]])
    return dict(top=round(float(pts[:, 2].max()), 2), radius=round(float(np.hypot(pts[:, 0], pts[:, 1]).max()), 2), bottom=round(float(pts[:, 2].min()), 2))


def glb_positions(path, lod):
    doc, binb = glbtools.read_glb(path)
    node = next(n for n in doc['nodes'] if n.get('name') == f'LOD{lod}')
    prims = doc['meshes'][node['mesh']]['primitives'] if 'mesh' in node else None
    if prims is None:  # LODs as parents of primitive nodes
        prims = []
        for c in node.get('children', []):
            prims += doc['meshes'][doc['nodes'][c]['mesh']]['primitives']
    pos, tris = [], 0
    for p in prims:
        a = doc['accessors'][p['attributes']['POSITION']]
        bv = doc['bufferViews'][a['bufferView']]
        off = bv.get('byteOffset', 0) + a.get('byteOffset', 0)
        stride = bv.get('byteStride', 12)
        raw = np.frombuffer(binb, dtype=np.uint8)
        arr = np.stack([np.frombuffer(binb, dtype='<f4', count=3, offset=off + i * stride) for i in range(a['count'])]) if a['count'] < 0 else \
            np.ndarray((a['count'], 3), dtype='<f4', buffer=binb, offset=off, strides=(stride, 4))
        pos.append(arr.astype(np.float64))
        tris += doc['accessors'][p['indices']]['count'] // 3
    return np.vstack(pos), tris


def glb_compare(key, name, lods):
    path = GENS[key][2] / f'{name}.glb'
    if not path.exists():
        return None
    res = []
    for k, (lod, bark, leaves) in enumerate(lods):
        try:
            gp, gt = glb_positions(path, k)
        except Exception as e:  # noqa
            res.append({'error': str(e)}); continue
        gp = np.stack([gp[:, 0], -gp[:, 2], gp[:, 1]], 1)   # glTF y-up back to Blender z-up: (x, y, z) = (x, -z_gltf, y_gltf)
        mine = np.vstack([bark.merged()[0], leaves.merged()[0]])
        rg = {tuple(r) for r in np.round(gp, 3)}
        rm = {tuple(r) for r in np.round(mine, 3)}
        # float32 storage: compare with a 2e-3 grid tolerance by also testing the neighbour via rounding to 2 dp
        rg2 = {tuple(r) for r in np.round(gp, 2)}; rm2 = {tuple(r) for r in np.round(mine, 2)}
        res.append(dict(glb_tris=gt, my_tris=bark.triangles + leaves.triangles,
                        glb_positions=len(rg), my_positions=len(rm), match3=len(rg & rm) / max(1, len(rg)), match2=len(rg2 & rm2) / max(1, len(rg2)),
                        max_abs_extent_glb=float(np.abs(gp).max()), max_abs_extent_mine=float(np.abs(mine).max())))
    return res


def dump_detail(cid, key, species, seed, sets, name=None):
    t0 = time.time()
    spec, tree, lods = build(key, species, seed, sets)
    meta = dict(id=cid, gen=key, species=species, seed=seed, sets=list(sets), name=name, spec=spec,
                tree=dict(height=tree.height, nodes=len(tree.nodes), leaves=len(tree.leaves), crown_radius=tree.crown_radius, cells=tree.cells),
                nodes=[[n.level, n.index, n.spine.length, n.radius, n.hidden, len(n.spine.points), int(n.trunk), int(n.mesh)] for n in tree.nodes],
                lods=[], bounds=bounds(lods))
    chunks = []
    for lod, bark, leaves in lods:
        entry = dict(lod=lod_json(lod), parts=[])
        for nm, m in (('bark', bark), ('leaves', leaves)):
            pos, nor, uv, col, tri = m.merged()
            entry['parts'].append(dict(name=nm, verts=len(pos), tris=len(tri)))
            for a, dt in ((pos, '<f8'), (nor, '<f8'), (uv, '<f8'), (col, '<f8'), (tri, '<i8')):
                chunks.append(np.ascontiguousarray(a, dtype=dt).tobytes())
        meta['lods'].append(entry)
    if name:
        sh = shipped(key).get(name + '.glb')
        meta['shipped_index'] = None if not sh else dict(lods=sh['lods'], bounds=sh['bounds'], height=sh['height'], crown_radius=sh['crown_radius'])
        meta['glb_compare'] = glb_compare(key, name, lods)
    (OUT / f'{cid}.json').write_text(json.dumps(meta))
    (OUT / f'{cid}.bin').write_bytes(b''.join(chunks))
    print(cid, f'{time.time() - t0:.1f}s', [(p['tris']) for e in meta['lods'] for p in e['parts']], file=sys.stderr)
    return meta


def all_entries():
    out = []
    for key, (gen, loader, shdir, libs) in GENS.items():
        for lib in libs:
            for i, e in enumerate(json.loads(lib.read_text())['trees']):
                out.append((key, e['species'], e.get('seed', i + 1), e.get('name'), e.get('set', [])))
    return out


DETAIL = [  # (key, name) from the libraries (these have shipped GLBs), plus unlisted seeds
    ('decid', 'oak_001'), ('decid', 'oak_004'), ('decid', 'maple_001'), ('decid', 'beech_002'), ('decid', 'elm_001'), ('decid', 'ash_001'), ('decid', 'birch_003'),
    ('decid', 'poplar_001'), ('decid', 'willow_002'), ('decid', 'sapling_004'), ('decid', 'aspen_001'),
    ('conifer', 'spruce_001'), ('conifer', 'spruce_013'), ('conifer', 'scots_pine_002'), ('conifer', 'cypress_001'), ('conifer', 'fir_001'), ('conifer', 'larch_001'),
    ('conifer', 'black_pine_001'), ('conifer', 'conifer_sapling_001'),
    ('bush', 'hazel_001'), ('bush', 'mugo_pine_001'), ('bush', 'bush_green_001'),
    ('sf', 'sf_plane_01'), ('sf', 'sf_ficus_01'), ('sf', 'sf_gum_01'), ('sf', 'sf_olive_01'), ('sf', 'sf_cypress_01'), ('sf', 'sf_mpine_01'), ('sf', 'sf_jacaranda_01'),
]
EXTRA = [('x_oak_7', 'decid', 'oak', 7, []), ('x_spruce_3', 'conifer', 'spruce', 3, []), ('x_ash_11', 'decid', 'ash', 11, [])]

if __name__ == '__main__':
    mode = sys.argv[1] if len(sys.argv) > 1 else 'both'
    entries = all_entries()
    byname = {(k, n): (sp, sd, st) for k, sp, sd, n, st in entries}
    if mode in ('detail', 'both'):
        ids = []
        for key, name in DETAIL:
            if (key, name) not in byname:
                print('missing', key, name, file=sys.stderr); continue
            sp, sd, st = byname[(key, name)]
            dump_detail(f'{key}-{name}', key, sp, sd, st, name); ids.append(f'{key}-{name}')
        for cid, key, sp, sd, st in EXTRA:
            dump_detail(cid, key, sp, sd, st); ids.append(cid)
        (OUT / 'index.json').write_text(json.dumps(ids))
    if mode in ('all', 'both'):
        rows = []
        t0 = time.time()
        for key, sp, sd, name, st in entries:
            try:
                spec, tree, lods = build(key, sp, sd, st)
            except Exception as e:  # noqa
                rows.append(dict(gen=key, species=sp, seed=sd, name=name, sets=st, error=str(e))); continue
            sh = shipped(key).get(f'{name}.glb')
            rows.append(dict(gen=key, species=sp, seed=sd, name=name, sets=st, nodes=len(tree.nodes), leaves=len(tree.leaves),
                             tris=[[b.triangles, l.triangles] for _, b, l in lods], bounds=bounds(lods), height=tree.height,
                             shipped=None if not sh else dict(lods=sh['lods'], bounds=sh['bounds'], height=sh['height'])))
        (OUT / 'all.json').write_text(json.dumps(rows))
        print('all', len(rows), f'{time.time() - t0:.0f}s', file=sys.stderr)
