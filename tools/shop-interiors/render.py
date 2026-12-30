# render.py -- photographs the rooms of rooms.py with Cycles, a layer at a time (runtime/shaders/shop-interiors.gdshaderinc says how they go together again).
#   nice -n 19 blender -b --factory-startup -P tools/shop-interiors/render.py -- --out=DIR [--city=french] [--only=cafe0,wine] [--spp=96] [--size=640x432] [--force] [--max=6] [--gpu=optix] [--threads=3]
# A room gives DIR/<city>/<id>.npz: for each layer its colour (linear, straight alpha), its depth 0..1 and the share of its light that is daylight.
# The camera stands D / ROOM_K in front of the glass, half way up, and the glass fills its frame: a point (x, y, z) of the box lands at (x, y) / (1 + ROOM_K z).
import bpy, sys, os, math, time, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kit, rooms
import json
import OpenImageIO as oiio
opt = {'out': '/tmp/rooms', 'city': 'french,american', 'only': '', 'spp': '96', 'size': '640x432', 'max': '6'}
for a in sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []: k, _, v = a.lstrip('-').partition('='); opt[k] = v or '1'
ROOM_K = 1.4                                   # geo/shop_interiors.hpp ROOM_K
DIM = {'lobby': (12, 8.5, 15), 'mall': (12, 8.5, 15), **rooms.rooms_more.HALLS}; ROOM = (5.0, 3.4, 6.0)
PXW, PXH = map(int, opt['size'].split('x')); SPP = int(opt['spp'])
SKY, STREET = (.62, .8, 1.0), (.30, .27, .23)  # the daylight at the glass: the sky's half and the street's
DAY_W = 2.2                                    # how bright (pack.py sets both lights level afterwards)
def setup():
    sc = bpy.context.scene; r = sc.render; r.engine = 'CYCLES'; c = sc.cycles; p = bpy.context.preferences.addons['cycles'].preferences; gpu = opt.get('gpu', '').upper()   # --gpu=optix|cuda|metal (Metal takes 7 GB for its path buffers), or the processor: under 1 GB
    if gpu: p.compute_device_type = gpu; p.get_devices()
    for d in p.devices if gpu else (): d.use = d.type == gpu
    c.device = 'GPU' if gpu else 'CPU'; c.samples = SPP; c.use_adaptive_sampling = True; c.adaptive_threshold = .03; c.use_denoising = True; c.denoiser = 'OPTIX' if gpu == 'OPTIX' else 'OPENIMAGEDENOISE'; c.denoising_use_gpu = False; c.use_auto_tile = not gpu; c.tile_size = 256; c.max_bounces = 7; c.diffuse_bounces = 4; c.glossy_bounces = 3; c.transmission_bounces = 3; c.transparent_max_bounces = 12; c.sample_clamp_indirect = 4; c.sample_clamp_direct = 20; c.caustics_reflective = c.caustics_refractive = False; c.blur_glossy = .5
    r.film_transparent = True; c.film_transparent_glass = False; r.resolution_x, r.resolution_y, r.resolution_percentage = PXW, PXH, 100; r.use_persistent_data = False; r.threads_mode = 'FIXED'; r.threads = int(opt.get('threads', 3))
    r.image_settings.media_type = 'MULTI_LAYER_IMAGE'; r.image_settings.file_format = 'OPEN_EXR_MULTILAYER'; r.image_settings.color_depth = '32'; r.image_settings.exr_codec = 'ZIP'; sc.view_settings.view_transform = 'Standard'
    vl = sc.view_layers[0]; vl.use_pass_z = True; vl.pass_alpha_threshold = .5; [vl.lightgroups.add(name=n) for n in ('lamp', 'day') if n not in vl.lightgroups]
    w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True; w.lightgroup = 'day'; t = w.node_tree; N, L = t.nodes, t.links; bg = next(n for n in N if n.type == 'BACKGROUND'); bg.inputs[1].default_value = DAY_W
    g, s, q, m = N.new('ShaderNodeTexCoord'), N.new('ShaderNodeSeparateXYZ'), N.new('ShaderNodeMapRange'), N.new('ShaderNodeMix'); m.data_type = 'RGBA'; q.inputs[1].default_value, q.inputs[2].default_value = .28, .5; L.new(g.outputs['Generated'], s.inputs[0]); L.new(s.outputs[2], q.inputs[0]); L.new(q.outputs[0], m.inputs[0]); m.inputs[6].default_value = (*STREET, 1); m.inputs[7].default_value = (*SKY, 1); L.new(m.outputs[2], bg.inputs[0])
def clear():
    for o in list(bpy.data.objects): bpy.data.objects.remove(o)
    for c in (bpy.data.meshes, bpy.data.lights, bpy.data.cameras):
        for x in list(c): c.remove(x)
def lights(k, W, H, D):
    for i, (p, w, size, col, aim, sy) in enumerate(k.lights):
        l = bpy.data.lights.new('l', 'AREA'); l.energy = w; l.color = [float(x) for x in np.minimum(col, 1)]; l.shape = 'RECTANGLE' if sy else 'DISK'; l.size = max(size, .02)
        if sy: l.size_y = sy
        o = bpy.data.objects.new('l', l); o.location = p[:3]; o.lightgroup = 'lamp'; o.visible_camera = False; bpy.context.scene.collection.objects.link(o)
        if aim: import mathutils; o.rotation_euler = (mathutils.Vector(aim) - mathutils.Vector(p[:3])).to_track_quat('-Z', 'Y').to_euler()
    l = bpy.data.lights.new('portal', 'AREA'); l.shape = 'RECTANGLE'; l.size, l.size_y = W, H; l.cycles.is_portal = True; o = bpy.data.objects.new('portal', l); o.location = (0, -.01, H / 2); o.rotation_euler = (math.radians(90), 0, 0); bpy.context.scene.collection.objects.link(o)
    f = D / ROOM_K; c = bpy.data.cameras.new('c'); c.sensor_fit = 'HORIZONTAL'; c.sensor_width = 36; c.lens = 36 * f / W; c.clip_start = f * .98; c.clip_end = 100; o = bpy.data.objects.new('c', c); o.location = (0, -f, H / 2); o.rotation_euler = (math.radians(90), 0, 0); bpy.context.scene.collection.objects.link(o); sc = bpy.context.scene; sc.camera = o
    a = (H / PXH) / (W / PXW); sc.render.pixel_aspect_x, sc.render.pixel_aspect_y = (1, a) if a >= 1 else (1 / a, 1); return f
def smooth(x, n=4):
    for ax in (0, 1):
        for r in (1, 2, n): x = (np.roll(x, r, ax) + x * 2 + np.roll(x, -r, ax)) / 4
    return x
def read(p, f, D):
    b = oiio.ImageBuf(p); out = {}
    for s in range(b.nsubimages):
        q = oiio.ImageBuf(p, s, 0); n = q.spec().channelnames; a = q.get_pixels(oiio.FLOAT)
        for i, c in enumerate(n): out[c.split('.', 1)[-1] if c.startswith('ViewLayer') else c] = a[..., i]
    g = lambda pre: np.stack([out[f'{pre}.{c}'] for c in 'RGB'], -1); C, A = g('Combined'), np.clip(out['Combined.A'], 0, 1); lum = lambda x: x @ np.array([.3, .6, .1]); ld, ll = smooth(np.minimum(lum(g('Combined_day')), 8)), smooth(np.minimum(lum(g('Combined_lamp')), 8))
    z = out.get('Depth.Z', out.get('Depth.V')); z = np.clip((np.where(z > 1e6, f + D, z) - f) / D, 0, 1); return np.concatenate([C / np.maximum(A, 1e-3)[..., None], A[..., None]], -1).astype(np.float16), z.astype(np.float32), (ld / np.maximum(ld + ll, 1e-6)).astype(np.float16), float(lum(g('Combined_day')).mean()), float(lum(g('Combined_lamp')).mean())
def main():
    setup(); sc = bpy.context.scene; done = 0
    for city in opt['city'].split(','):
        os.makedirs(f"{opt['out']}/{city}", exist_ok=True); L = rooms.ROOMS[city]; json.dump([(r[0], r[1]) for r in L], open(f"{opt['out']}/{city}.json", 'w')); print('ROOMS', city, len(L), flush=True)
        for rid, kind, fn, v, seed in L:
            if opt['only'] and not any(rid == o or kind == o for o in opt['only'].split(',')): continue
            dst = f"{opt['out']}/{city}/{rid}.npz"; t = time.time()
            if os.path.exists(dst) and 'force' not in opt: continue
            if done >= int(opt['max']): print('MORE', flush=True); return   # a fresh Blender now and then gives its memory back (make.sh)
            done += 1
            try:
                clear(); W, H, D = DIM.get(kind, ROOM); k = kit.Kit(seed, W, H, D); fn(k, v, city == 'french'); k.bake(); f = lights(k, W, H, D); res = {}
                tb = time.time() - t
                if 'dry' in opt: print(f'DRY {city} {rid} {tb:.1f} s, faces {sum(len(m.polygons) for m in bpy.data.meshes)}, lights {len(k.lights)}, layers {sorted({o["layer"] for o in bpy.data.objects if o.type == "MESH"})}', flush=True); continue
                for l in range(3):
                    for o in bpy.data.objects:
                        if o.type == 'MESH': o.visible_camera = o['layer'] == l
                    if l and not any(o.type == 'MESH' and o['layer'] == l for o in bpy.data.objects): res[f'c{l}'], res[f'z{l}'], res[f's{l}'] = np.zeros((PXH, PXW, 4), np.float16), np.ones((PXH, PXW), np.float32), np.zeros((PXH, PXW), np.float16); continue
                    p = f"{opt['out']}/_{os.getpid()}_{l}.exr"; sc.render.filepath = p; bpy.ops.render.render(write_still=True); c, z, s, d, w = read(p, f, D); os.remove(p); res[f'c{l}'], res[f'z{l}'], res[f's{l}'] = c, z, s
                    if l == 0: res['mean'] = np.array([d, w])
                np.savez(dst, **res); print(f'ROOM {city} {rid} build {tb:.1f} s, all {time.time() - t:.1f} s, faces {sum(len(m.polygons) for m in bpy.data.meshes)}, day {res["mean"][0]:.2f} lamp {res["mean"][1]:.2f}', flush=True)
            except Exception: import traceback; print('FAILED', city, rid, traceback.format_exc()[-900:], flush=True)
main()
