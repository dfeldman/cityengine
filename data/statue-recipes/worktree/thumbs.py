import bpy,sys,math,os,json
from mathutils import Vector
A=sys.argv[sys.argv.index('--')+1:]; L=json.load(open(A[0]))[int(A[2])::int(A[3])]; out=A[1]; os.makedirs(out,exist_ok=True)
for i,f in L:
    try:
        bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=f); sc=bpy.context.scene; ms=[o for o in sc.objects if o.type=='MESH']
        sc.render.engine='BLENDER_WORKBENCH'; sc.display.shading.light='STUDIO'; sc.display.shading.color_type='TEXTURE'; sc.render.resolution_x=sc.render.resolution_y=150; sc.view_settings.view_transform='Standard'; sc.view_settings.exposure=1.0
        b=[o.matrix_world@Vector(k) for o in ms for k in o.bound_box]; lo=Vector([min(p[k] for p in b) for k in range(3)]); hi=Vector([max(p[k] for p in b) for k in range(3)]); m=(lo+hi)/2
        c=bpy.data.objects.new('c',bpy.data.cameras.new('c')); sc.collection.objects.link(c); sc.camera=c; c.data.type='ORTHO'; c.data.ortho_scale=1.05*max(hi-lo); c.data.clip_end=1000
        a=math.radians(25); c.location=m+Vector((-math.sin(a)*30,-math.cos(a)*30,0)); c.rotation_euler=(math.pi/2,0,-a); sc.render.filepath=f'{out}/{i}.png'; bpy.ops.render.render(write_still=True)
    except Exception as e: print('BAD',i,e)
