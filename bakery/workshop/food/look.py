# blender -b -P look.py -- OUTDIR A.glb B.glb ... : each coloured mesh from two sides, 40 degrees above (as the rider sees the basket) -> OUTDIR/NAME-0.png, -1.png; prints LOOK {name, tris, size, tex}. Processor only.
import bpy, sys, math, os, json
from mathutils import Vector
A = sys.argv[sys.argv.index('--') + 1:]
for f in A[1:]:
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=f); sc = bpy.context.scene; ms = [o for o in sc.objects if o.type == 'MESH']; n = os.path.basename(f)[:-4]
    P = [o.matrix_world @ v.co for o in ms for v in o.data.vertices]; lo = Vector([min(p[i] for p in P) for i in range(3)]); hi = Vector([max(p[i] for p in P) for i in range(3)]); mid = (lo + hi) / 2
    print('LOOK ' + json.dumps(dict(name=n, tris=sum(len(p.vertices) - 2 for o in ms for p in o.data.polygons), size=[round(k, 3) for k in hi - lo], tex=[list(i.size) for i in bpy.data.images if i.size[0]])), flush=True)
    sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.cycles.samples = 16; sc.cycles.use_denoising = False; sc.render.threads_mode = 'FIXED'; sc.render.threads = 6; sc.view_settings.view_transform = 'Standard'; sc.render.resolution_x = sc.render.resolution_y = 260
    w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = (.75, .78, .82, 1); s = bpy.data.objects.new('s', bpy.data.lights.new('s', 'SUN')); s.data.energy = 2; s.rotation_euler = (.7, 0, -.6); sc.collection.objects.link(s)
    c = bpy.data.objects.new('c', bpy.data.cameras.new('c')); sc.collection.objects.link(c); sc.camera = c; c.data.type = 'ORTHO'; c.data.ortho_scale = (hi - lo).length * .95
    for i, y in enumerate((180, 0)):
        e, z = math.radians(40), math.radians(y); c.rotation_euler = (math.radians(50), 0, z); c.location = mid + 4 * Vector((math.sin(z) * math.cos(e), -math.cos(z) * math.cos(e), math.sin(e))); sc.render.filepath = f'{A[0]}/{n}-{i}.png'; bpy.ops.render.render(write_still=True)
