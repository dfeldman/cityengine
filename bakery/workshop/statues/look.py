# blender -b -P look.py -- outdir yaws a.glb b.glb ... : textured previews (workbench), one png per model and yaw
import bpy,sys,math,os
from mathutils import Vector
A=sys.argv[sys.argv.index('--')+1:]; out=A[0]; os.makedirs(out,exist_ok=True)
for f in A[2:]:
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=f); sc=bpy.context.scene; ms=[o for o in sc.objects if o.type=='MESH']
    sc.render.engine='BLENDER_WORKBENCH'; sc.display.shading.light='STUDIO'; sc.display.shading.color_type='TEXTURE'; sc.render.resolution_x=sc.render.resolution_y=300; sc.view_settings.view_transform='Standard'
    b=[o.matrix_world@Vector(k) for o in ms for k in o.bound_box]; lo=Vector([min(p[i] for p in b) for i in range(3)]); hi=Vector([max(p[i] for p in b) for i in range(3)]); m=(lo+hi)/2; d=hi-lo
    print('LOOK',os.path.basename(f),[round(x,3) for x in lo],[round(x,3) for x in hi],sum(len(o.data.polygons) for o in ms))
    c=bpy.data.objects.new('c',bpy.data.cameras.new('c')); sc.collection.objects.link(c); sc.camera=c; c.data.type='ORTHO'; c.data.ortho_scale=1.08*max(d); c.data.clip_end=1000
    for y in A[1].split(','):
        a=math.radians(float(y)); c.location=m+Vector((-math.sin(a)*30,-math.cos(a)*30,0)); c.rotation_euler=(math.pi/2,0,-a); sc.render.filepath=f'{out}/{os.path.basename(f)[:-4]}_{int(float(y)):03d}.png'; bpy.ops.render.render(write_still=True)
