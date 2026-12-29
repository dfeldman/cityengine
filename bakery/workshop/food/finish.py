# blender -b -P finish.py -- OUTDIR NAME=SIZE=in.glb ... : painted mesh -> game mesh: welded, smooth normals, largest side SIZE metres, middle at x = z = 0, foot at y = 0, one 512 px WebP base colour, nothing else
import bpy, sys, os, math
import numpy as np
from mathutils import Matrix
A = sys.argv[sys.argv.index('--') + 1:]; os.makedirs(A[0], exist_ok=True); PX = 512; CUT = '/scratch/bh/food/cut'; MOST = 2.6
for a in A[1:]:
    n, size, f = a.split('='); bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=f); o = next(o for o in bpy.context.scene.objects if o.type == 'MESH')
    bpy.context.view_layer.objects.active = o; o.select_set(True); bpy.ops.object.parent_clear(type='CLEAR_KEEP_TRANSFORM'); bpy.ops.object.transform_apply()
    V = [v.co for v in o.data.vertices]; lo = [min(v[i] for v in V) for i in range(3)]; hi = [max(v[i] for v in V) for i in range(3)]; s = float(size) / max(h - l for h, l in zip(hi, lo))
    o.data.transform(Matrix.Scale(s, 4) @ Matrix.Translation((-(lo[0] + hi[0]) / 2, -(lo[1] + hi[1]) / 2, -lo[2])))
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.remove_doubles(threshold=1e-5); bpy.ops.object.mode_set(mode='OBJECT')
    try: bpy.ops.mesh.customdata_custom_splitnormals_clear()
    except RuntimeError: pass
    bpy.ops.object.shade_smooth_by_angle(angle=math.radians(50))
    m = o.data.materials[0]; T = m.node_tree; b = next(k for k in T.nodes if k.type == 'BSDF_PRINCIPLED'); l = b.inputs['Base Color'].links; im = l[0].from_node
    while im.type != 'TEX_IMAGE': im = next(i for i in im.inputs if i.links).links[0].from_node
    # Trellis paints darker than the picture: lift by the ratio of the means (surface-weighted texels against the cut-out)
    I = im.image; W, H = I.size; X = np.empty(W * H * 4, 'f'); I.pixels.foreach_get(X); X = X.reshape(H, W, 4); uv = o.data.uv_layers.active.data
    U = np.array([np.mean([uv[l].uv for l in p.loop_indices], 0) for p in o.data.polygons]); w = np.array([p.area for p in o.data.polygons]); q = X[np.clip((U[:, 1] * H).astype(int), 0, H - 1), np.clip((U[:, 0] * W).astype(int), 0, W - 1), :3]; mean = (q * w[:, None]).sum(0) / w.sum()
    c = bpy.data.images.load(f'{CUT}/p-{n}.png'); Y = np.empty(c.size[0] * c.size[1] * 4, 'f'); c.pixels.foreach_get(Y); Y = Y.reshape(-1, 4); want = Y[Y[:, 3] > .9, :3].mean(0); g = float(np.clip(want.mean() / mean.mean(), 1, MOST))
    print('GAIN', n, round(want.mean() / mean.mean(), 2), [round(float(v), 2) for v in mean], [round(float(v), 2) for v in want], flush=True)
    X[:, :, :3] = np.clip(X[:, :, :3], 0, 1) * g / (1 + np.clip(X[:, :, :3], 0, 1) * (g - 1)); I.pixels.foreach_set(X.ravel()); I.update()
    I.scale(PX, PX); T.links.new(im.outputs['Color'], b.inputs['Base Color'])
    for k in ('Metallic', 'Roughness', 'Normal', 'Alpha'):
        for q in list(b.inputs[k].links): T.links.remove(q)
    b.inputs['Metallic'].default_value = 0; b.inputs['Roughness'].default_value = .8; b.inputs['Alpha'].default_value = 1; o.name = o.data.name = m.name = n
    bpy.ops.export_scene.gltf(filepath=f'{A[0]}/{n}.glb', export_format='GLB', export_image_format='WEBP', export_image_quality=84, use_selection=True); print('DONE', n, os.path.getsize(f'{A[0]}/{n}.glb'), flush=True)
