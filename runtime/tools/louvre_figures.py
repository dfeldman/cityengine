"""louvre_figures.py: our own statue models thinned for the niches of the Louvre -> runtime/geo/landmarks/louvre_figure_data.hpp. On ml1:
  blender -b --python louvre_figures.py -- OUT TRIANGLES NAME …      writes OUT.hpp and a picture OUT.jpg; NAMEs are folders of assetkit/public/img2glb/paris (MODELS=another folder)"""
import bpy,sys,os,math
from mathutils import Matrix,Vector
a=sys.argv[sys.argv.index('--')+1:]; out=a[0]; N=int(a[1]); R=os.environ.get('MODELS','/scratch/ce/game/share/kits/assetkit/public/img2glb/paris/')
import json,struct
def plain(p):
    b=open(p,'rb').read(); n=struct.unpack('<I',b[12:16])[0]; j=json.loads(b[20:20+n]); rest=b[20+n:]; print('EXT',j.get('extensionsRequired'))
    for k in ('materials','textures','images','samplers','extensionsRequired','extensionsUsed'): j.pop(k,None) if k!='extensionsRequired' else j.__setitem__(k,[e for e in j.get(k,[]) if 'basisu' not in e and 'texture' not in e])
    if not j['extensionsRequired']: j.pop('extensionsRequired')
    else: j['extensionsUsed']=j['extensionsRequired']
    for m in j['meshes']:
        for q in m['primitives']: q.pop('material',None)
    t=json.dumps(j).encode(); t+=b' '*(-len(t)%4); o='/tmp/lfig_in.glb'; open(o,'wb').write(b'glTF'+struct.pack('<II',2,20+len(t)+len(rest))+struct.pack('<I',len(t))+b'JSON'+t+rest); return o
hdr=['// louvre_figure_data.hpp — made by tools/louvre_figures.py (Blender on ml1): our own statue models thinned for the Louvre\'s niches. x y z in 1/20000 of the height, y up, front +z.','#pragma once','#include <cstdint>','namespace geo::louvre_figs {']
bpy.ops.wm.read_factory_settings(use_empty=True); sc=bpy.context.scene; objs=[]
for i,n in enumerate(a[2:]):
    before=set(bpy.data.objects); bpy.ops.import_scene.gltf(filepath=plain(R+n+'/'+n+'.lod1.glb')); new=[o for o in bpy.data.objects if o not in before]; ms=[o for o in new if o.type=='MESH']
    bpy.ops.object.select_all(action='DESELECT')
    for o in ms: o.select_set(True)
    bpy.context.view_layer.objects.active=ms[0]
    if len(ms)>1: bpy.ops.object.join()
    o=ms[0]; mw=o.matrix_world.copy(); o.parent=None; o.data.transform(mw); o.matrix_world=Matrix()
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.remove_doubles(threshold=1e-4); bpy.ops.object.mode_set(mode='OBJECT')
    o.data.update(); t0=sum(len(p.vertices)-2 for p in o.data.polygons); d=o.modifiers.new('d','DECIMATE'); d.ratio=min(1,N/t0); d.use_collapse_triangulate=True; bpy.ops.object.modifier_apply(modifier='d')
    v=[x.co.copy() for x in o.data.vertices]; z0=min(p.z for p in v); h=max(p.z for p in v)-z0; low=[p for p in v if p.z<z0+h*.3]; cx=(min(p.x for p in low)+max(p.x for p in low))/2; cy=(min(p.y for p in low)+max(p.y for p in low))/2
    o.data.transform(Matrix.Scale(1/h,4)@Matrix.Translation((-cx,-cy,-z0))); o.data.update(); v=[x.co for x in o.data.vertices]; T=[tuple(p.vertices) for p in o.data.polygons]
    q=[(round(p.x*20000),round(p.z*20000),round(-p.y*20000)) for p in v]
    hdr.append(f'// {n}'); hdr.append(f'inline constexpr int NV{i} = {len(q)}, NT{i} = {len(T)};'); hdr.append(f'inline constexpr int16_t V{i}[] = {{'+','.join(str(c) for p in q for c in p)+'};'); hdr.append(f'inline constexpr uint16_t T{i}[] = {{'+','.join(str(c) for t in T for c in t)+'};')
    print('FIG',n,t0,'->',len(T),'size',[round(max(p[k] for p in v)-min(p[k] for p in v),2) for k in range(3)])
    o.location=(i*1.0,0,0); o.data.materials.clear(); [setattr(p,'use_smooth',True) for p in o.data.polygons]
hdr.append('}  // namespace geo::louvre_figs'); open(out+'.hpp','w').write('\n'.join(hdr)+'\n')
n=len(a)-2; cam=bpy.data.objects.new('c',bpy.data.cameras.new('c')); sc.collection.objects.link(cam); cam.data.type='ORTHO'; cam.data.ortho_scale=n*1.0; cam.location=((n-1)/2,-5,.5); cam.rotation_euler=(math.pi/2,0,0); sc.camera=cam
sc.render.engine='CYCLES'; sc.cycles.device='CPU'; sc.cycles.samples=12; sc.render.resolution_x=150*n; sc.render.resolution_y=170; L=bpy.data.objects.new('l',bpy.data.lights.new('l','SUN')); L.data.energy=4; L.rotation_euler=(.9,.5,0); sc.collection.objects.link(L); w=bpy.data.worlds.new('w'); sc.world=w; w.color=(.2,.2,.2); sc.render.image_settings.file_format='JPEG'; sc.render.filepath=out+'.jpg'; bpy.ops.render.render(write_still=True)
