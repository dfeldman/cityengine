# letters-bake.py — the outlines of the project's sign typefaces (tools/signgen/signs.json `fonts`, macOS system fonts) as flat triangles and edge loops for the 3D
# lettering (geo/letters3d.hpp). Writes geo/letters3d_data.hpp: whole numbers, 1000 = the height of a capital H. No word is baked, only letters: any sign is set at run time.
#   blender -b -P port/tools/letters-bake.py        (seconds; only when a typeface or a letter is added)
import bpy, bmesh, json, os
HERE = os.path.dirname(os.path.abspath(__file__)); F = json.load(open(os.path.join(HERE, '../../tools/signgen/signs.json')))['fonts']
RES = 2        # curve steps between two control points (more = rounder, heavier)
FEW = {'didone', 'script', 'brush'}   # their outlines have so many points already that one step is enough
# name: font, extra weight (share of the em, both ways), italic
STYLES = [('grotesque', 'grotesque', 0), ('grotesqueB', 'grotesque', .016), ('condensed', 'condensed', 0), ('block', 'block', 0), ('roman', 'roman', 0), ('romanB', 'roman', .012), ('serif', 'serif', 0),
          ('slab', 'slab', 0), ('engraved', 'engraved', 0), ('didone', 'didone', .004), ('script', 'script', .012), ('brush', 'brush', 0), ('bolditalic', 'bolditalic', 0)]
CAPS = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789'&-.,!:/ÉÈÊÔÇÂÎ·’é"
LOW = 'abcdefghijklmnopqrstuvwxyzèêôçâî'
FULL = {'grotesque', 'grotesqueB', 'roman', 'serif', 'script', 'brush', 'bolditalic', 'condensed', 'block', 'didone', 'slab', 'romanB'}
bpy.ops.wm.read_factory_settings(use_empty=True)
out = []; index = []
for name, face, fat in STYLES:
    font = bpy.data.fonts.load(F[face]); font2 = font
    def mesh(s, off=0.0):
        c = bpy.data.curves.new('t', 'FONT'); c.body = s; c.font = font; c.resolution_u = 1 if name in FEW else RES; c.fill_mode = 'FRONT'; c.offset = off
        o = bpy.data.objects.new('t', c); bpy.context.collection.objects.link(o); bpy.context.view_layer.update()
        m = bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get())); bpy.data.objects.remove(o); return m
    def box(m): xs = [v.co.x for v in m.vertices]; ys = [v.co.y for v in m.vertices]; return min(xs), max(xs), min(ys), max(ys)
    h = box(mesh('H')); cap = h[3] - h[2]; hh = box(mesh('HH')); advH = (hh[1] - h[1]); K = 1000 / (cap + 2 * fat)
    n = 0
    for ch in ' ' + CAPS + (LOW if name in FULL else ''):
        b = box(mesh('H' + ch + 'H')); adv = b[1] - h[1] - advH
        V = []; T = []; L = []
        if ch != ' ':
            m = mesh(ch, fat); bm = bmesh.new(); bm.from_mesh(m); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-4); bmesh.ops.triangulate(bm, faces=bm.faces)
            for f in bm.faces:
                f.normal_update()
                if f.normal.z < 0: f.normal_flip()
            nxt = {}
            for f in bm.faces:
                for lp in f.loops:
                    if len(lp.edge.link_faces) == 1: nxt.setdefault(lp.vert, []).append(lp.link_loop_next.vert)
            ids = {}
            while nxt:
                a = next(iter(nxt)); loop = []; v = a
                while v in nxt:
                    w = nxt[v].pop()
                    if not nxt[v]: del nxt[v]
                    loop.append(v); v = w
                    if v is a: break
                if len(loop) < 3: continue
                L.append(len(loop))
                for v in loop: ids.setdefault(v, len(V)); V.append((round(v.co.x * K), round((v.co.y + fat) * K)))
            for v in bm.verts:   # (inside the letter: where two of the font's strokes cross)
                if v not in ids and v.link_faces: ids[v] = len(V); V.append((round(v.co.x * K), round((v.co.y + fat) * K)))
            T = [[ids[v] for v in f.verts] for f in bm.faces]
            A = sum(abs((V[b][0] - V[a][0]) * (V[c][1] - V[a][1]) - (V[c][0] - V[a][0]) * (V[b][1] - V[a][1])) for a, b, c in T); B = i0 = 0
            for l in L:
                P = V[i0:i0 + l]; i0 += l; B += sum(P[i][0] * P[(i + 1) % l][1] - P[(i + 1) % l][0] * P[i][1] for i in range(l))
            if abs(A - abs(B)) > 0.02 * A: print('AREA', name, ch, A, B, 'loops', L)
            bm.free()
            if not T: continue
        index.append((name, ord(ch), len(out))); n += 1
        out += [round(adv * K), len(L), *L, len(V), *[c for p in V for c in p], len(T), *[i for t in T for i in t]]
    print('STYLE', name, n, 'letters', len(out), 'numbers so far')
names = [s[0] for s in STYLES]
with open(os.path.join(HERE, '../geo/letters3d_data.hpp'), 'w') as f:
    f.write('// letters3d_data.hpp — written by tools/letters-bake.py (never by hand): the outlines of the sign typefaces; read by letters3d.hpp. A letter: advance, loops, their lengths, points, x y ..., triangles, i j k ...\n#pragma once\nnamespace geo { namespace letters3d { namespace data {\n')
    f.write('inline const char* const STYLES[] = {' + ', '.join(f'"{n}"' for n in names) + '};\ninline const int INDEX[][3] = {\n' + ',\n'.join(', '.join(f'{{{names.index(a)},{b},{c}}}' for a, b, c in index[i:i + 12]) for i in range(0, len(index), 12)) + '};\ninline const short D[] = {\n')
    f.write(',\n'.join(','.join(map(str, out[i:i + 60])) for i in range(0, len(out), 60)) + '};\n}}}\n')
