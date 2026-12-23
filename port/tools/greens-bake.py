# greens-bake.py — the free plant and pot models (Poly Haven, CC0; build/live/ph) thinned to three levels and packed for geo/greens.hpp:
#   blender --background --factory-startup --disable-autoexec --python tools/greens-bake.py -- PH_DIR OUT_DIR
# out: greens.json (name, kind, box, first/count of every level), greens.bin (vertices 24 bytes: 3 f32, 4 s8 normal, 2 u16 uv 0..2, u32 layer; then u16 indices), greens-c.png (colour + cut), greens-n.png (normal xy, roughness, shade): square pictures, one under the other
import bpy, json, math, os, random, struct, sys
import numpy as np
SRC, OUT = sys.argv[sys.argv.index('--') + 1:][:2]; SIZE, FINE = 512, 256   # the colour's side; the relief's
# name, folder, parts (indices of its meshes; None = all), kind, height wanted (m; None = as it is), triangles near
ITEMS = [
    ('palm_pot', 'potted_plant_01', None, 'potted', None, 5000), ('bush_pot', 'potted_plant_02', None, 'potted', None, 4200), ('succulent_pot', 'potted_plant_04', None, 'potted', None, 2200),
    ('clay', 'planter_pot_clay', None, 'pot', None, 900), ('box_a', 'planter_box_01', None, 'box', None, 1100), ('box_b', 'planter_box_02', None, 'box', None, 1300), ('box_c', 'planter_box_03', None, 'box', None, 1300),
    ('shrub_a', 'shrub_03', [0], 'plant', None, 1500), ('shrub_b', 'shrub_03', [1], 'plant', None, 1400), ('shrub_c', 'shrub_04', [0], 'plant', None, 3000), ('shrub_d', 'shrub_02', [0], 'plant', None, 3000), ('anthurium', 'anthurium_botany_01', [2], 'plant', None, 2600), ('calathea', 'calathea_orbifolia_01', [0], 'plant', None, 2400),
    ('periwinkle', 'periwinkle_plant', [3], 'plant', None, 2600), ('periwinkle_b', 'periwinkle_plant', [5], 'plant', None, 2600), ('fern', 'fern_02', [0], 'plant', None, 2384), ('fern_b', 'fern_02', [2], 'plant', None, 784), ('empodium', 'flower_empodium', [0], 'plant', None, 758), ('empodium_b', 'flower_empodium', [2], 'plant', None, 933),
    ('gazania', 'flower_gazania', [0], 'plant', None, 1800), ('weed', 'weed_plant_02', [0], 'weed', None, 1100), ('weed_b', 'weed_plant_02', [2], 'weed', None, 900), ('nettle', 'nettle_plant', [0], 'weed', None, 2200), ('dandelion', 'dandelion_01', [0], 'weed', None, 1600), ('sorrel', 'shrub_sorrel_01', [4], 'weed', None, 990)]
LEVEL = (1.0, 0.30, 0.075); layers, items, V, I = [], [], bytearray(), bytearray(); layerOf = {}
def picture(img, size):
    if img is None: return None
    w, h = img.size; a = np.empty(w * h * 4, np.float32); img.pixels.foreach_get(a); a = a.reshape(h, w, 4); k = max(1, w // size); a = a[:h // k * k, :w // k * k]; return a.reshape(h // k, k, w // k, k, 4)
def shrink(a, cut):   # mean of blocks; a cut-out's colour weighs by its cut, so no dark rims
    if a is None: return None
    if not cut: return a.mean((1, 3))
    m = a[..., 3:4]; s = m.sum((1, 3)); flat = (a[..., :3] * m).sum((0, 1, 2, 3)) / max(m.sum(), 1e-6); c = np.where(s > 0.01, (a[..., :3] * m).sum((1, 3)) / np.maximum(s, 1e-6), flat); return np.concatenate([c, s / (a.shape[1] * a.shape[3])], 2)
def source(mat):
    out = {}
    for n in mat.node_tree.nodes:
        if n.type != 'TEX_IMAGE' or not n.image: continue
        f = os.path.basename(n.image.filepath).lower() + n.image.name.lower(); k = 'n' if 'nor' in f else 'a' if ('arm' in f or 'rough' in f) else 'c'; out.setdefault(k, n.image)
    return out
def cutOf(mat):   # the site gives the cut as a picture of its own, for a pot's plant and not for the pot
    d = f'{SRC}/{FOLDER}/textures'; f = [q for q in sorted(os.listdir(d)) if ('alpha' in q or 'opacity' in q) and not ('leaves' in q and 'leaves' not in mat.name)]
    if not f or mat.name.endswith('_pot'): return None
    im = bpy.data.images.load(d + '/' + f[0]); im.colorspace_settings.name = 'Non-Color'; return im
def layer(mat):
    key = mat.name.split('.')[0]
    if key in layerOf: return layerOf[key]
    s = source(mat); c = picture(s.get('c'), SIZE); al = picture(cutOf(mat), SIZE); cut = al is not None
    if cut and al.shape == c.shape: c[..., 3] = al[..., 0]
    elif cut: raise SystemExit(f'{key}: colour {c.shape} and cut {al.shape} differ')
    c = shrink(c, cut); n = s.get('n'); a = s.get('a')
    if n: n.colorspace_settings.name = 'Non-Color'
    if a: a.colorspace_settings.name = 'Non-Color'
    n, a = shrink(picture(n, FINE), False), shrink(picture(a, FINE), False); q = np.zeros((FINE, FINE, 4), np.float32); q[...] = (0.5, 0.5, 0.7, 1.0)
    if n is not None: q[..., :2] = n[..., :2]
    if a is not None: q[..., 2] = a[..., 1]; q[..., 3] = a[..., 0]
    layerOf[key] = len(layers); layers.append((c, q, cut)); print('layer', len(layers) - 1, mat.name, 'cut' if cut else ''); return layerOf[key]
def islands(me):
    p = list(range(len(me.vertices)))
    def f(i):
        while p[i] != i: p[i] = p[p[i]]; i = p[i]
        return i
    for e in me.edges: p[f(e.vertices[0])] = f(e.vertices[1])
    g = {}
    for i in range(len(p)): g.setdefault(f(i), []).append(i)
    return list(g.values())
def thin(ob, want):   # collapse; where that would leave less than 8 triangles a leaf, take leaves away first and let the others grow
    ob.data = ob.data.copy(); me = ob.data; tris = len(me.loop_triangles) or sum(len(p.vertices) - 2 for p in me.polygons); g = islands(me)
    keep = len(g) if len(g) < 12 else min(len(g), max(10, int(want / 8)))
    if keep < len(g):
        random.seed(5); size = {id(q): len(q) for q in g}; g.sort(key=lambda q: -len(q)); big = g[:keep // 6]; rest = g[keep // 6:]; random.shuffle(rest); live = big + rest[:keep - len(big)]; dead = [i for q in rest[keep - len(big):] for i in q]; grow = min(1.9, math.sqrt(len(g) / keep))
        for q in live[len(big):]:
            c = sum((me.vertices[i].co for i in q), me.vertices[q[0]].co * 0) / len(q)
            for i in q: me.vertices[i].co = c + (me.vertices[i].co - c) * grow
        import bmesh; b = bmesh.new(); b.from_mesh(me); b.verts.ensure_lookup_table(); bmesh.ops.delete(b, geom=[b.verts[i] for i in dead], context='VERTS'); b.to_mesh(me); b.free(); tris = sum(len(p.vertices) - 2 for p in me.polygons)
    if tris > want: m = ob.modifiers.new('d', 'DECIMATE'); m.ratio = want / tris; m.use_collapse_triangulate = True
    return ob
def level(obs, want):
    total = sum(sum(len(p.vertices) - 2 for p in o.data.polygons) for o in obs); P, N, U, L = [], [], [], []; dg = None; made = []
    for o in obs:
        t = sum(len(p.vertices) - 2 for p in o.data.polygons); q = o.copy(); bpy.context.collection.objects.link(q); made.append((thin(q, max(12, int(want * max(t / total, 0.04)))), layer(o.data.materials[0])))
    bpy.context.view_layer.update(); dg = bpy.context.evaluated_depsgraph_get()
    for q, la in made:
        e = q.evaluated_get(dg); me = e.to_mesh(); me.calc_loop_triangles(); w = q.matrix_world; nw = w.to_3x3().inverted().transposed(); uv = me.uv_layers.active.data; nor = me.corner_normals
        for t in me.loop_triangles:
            for l in t.loops: v = w @ me.vertices[me.loops[l].vertex_index].co; n = (nw @ nor[l].vector).normalized(); P.append((v.x, v.z, -v.y)); N.append((n.x, n.z, -n.y)); U.append((uv[l].uv[0] % 2.0, (1 - uv[l].uv[1]) % 2.0)); L.append(la)
        e.to_mesh_clear(); bpy.data.objects.remove(q)
    return P, N, U, L
for name, folder, parts, kind, tall, near in ITEMS:
    FOLDER = folder; bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=f'{SRC}/{folder}/{folder}.gltf'); obs = sorted([o for o in bpy.context.scene.objects if o.type == 'MESH'], key=lambda o: o.name); full = obs
    if parts is not None: obs = [obs[i] for i in parts if i < len(obs)] or obs[:1]
    levels = []; box = None
    for k in LEVEL:
        P, N, U, L = level(obs, int(near * k)); a = np.array(P)
        if box is None: lo, hi = a.min(0), a.max(0); foot = a[a[:, 1] < lo[1] + 0.12 * (hi[1] - lo[1])] if kind != 'box' else a; mid = (foot.min(0) + foot.max(0)) / 2; mid[1] = 0 if kind != 'box' and kind != 'pot' and lo[1] > -0.15 else lo[1]; box = [round(float(v), 4) for v in (*(lo - mid), *(hi - mid))]
        seen, base, idx = {}, len(V) // 24, []
        for p, n, u, la in zip(a - mid, N, U, L):
            r = struct.pack('<3f4b2HI', *map(float, p), *[int(round(max(-1, min(1, v)) * 127)) for v in n], 0, int(u[0] * 32767), int(u[1] * 32767), la)
            if r not in seen: seen[r] = len(seen); V.extend(r)
            idx.append(seen[r])
        first = len(I) // 2; I.extend(struct.pack(f'<{len(idx)}H', *idx)); levels.append([base, len(seen), first, len(idx)])
    items.append({'name': name, 'kind': kind, 'box': box, 'levels': levels}); print('item', name, kind, 'box', box, 'triangles', [q[3] // 3 for q in levels])
for tag, w in (('c', 0), ('n', 1)):
    a = np.concatenate([q[w][::-1] for q in layers], 0); h = a.shape[0]; im = bpy.data.images.new('o' + tag, a.shape[1], h, alpha=True, is_data=True); im.pixels.foreach_set(a[::-1].astype(np.float32).ravel()); im.filepath_raw = f'{OUT}/greens-{tag}.png'; im.file_format = 'PNG'; im.save()
open(OUT + '/greens.bin', 'wb').write(bytes(V) + bytes(I)); json.dump({'size': SIZE, 'fine': FINE, 'layers': len(layers), 'cut': [bool(q[2]) for q in layers], 'vertexBytes': 24, 'vertices': len(V) // 24, 'items': items}, open(OUT + '/greens.json', 'w')); print('DONE', len(layers), 'layers', len(V) // 24, 'vertices', len(I) // 6, 'triangles')
