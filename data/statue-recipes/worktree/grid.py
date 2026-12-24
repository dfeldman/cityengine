# blender -b -P grid.py -- out.png model.glb : front (from -y), side (from +x), back, other side; ortho, 1 m grid drawn after
import bpy,sys,math,json
from mathutils import Vector
A=sys.argv[sys.argv.index('--')+1:]; bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=A[1]); o=[x for x in bpy.data.objects if x.type=='MESH']
P=[x.matrix_world@v.co for x in o for v in x.data.vertices]; lo=[min(p[i] for p in P) for i in range(3)]; hi=[max(p[i] for p in P) for i in range(3)]; c=Vector([(a+b)/2 for a,b in zip(lo,hi)]); S=max(b-a for a,b in zip(lo,hi))*1.08
sc=bpy.context.scene; sc.render.engine='BLENDER_WORKBENCH'; sc.display.shading.light='STUDIO'; sc.display.shading.color_type='TEXTURE'; sc.render.resolution_x=sc.render.resolution_y=480; cam=bpy.data.cameras.new('c'); cam.type='ORTHO'; cam.ortho_scale=S; k=bpy.data.objects.new('c',cam); sc.collection.objects.link(k); sc.camera=k; sc.view_settings.view_transform='Standard'
for i,a in enumerate((0,90,180,270)):
    t=math.radians(a); d=Vector((math.sin(t),-math.cos(t),0)); k.location=c+d*30; k.rotation_euler=(math.pi/2,0,t); cam.clip_end=100; sc.render.filepath=f'{A[0]}-{i}.png'; bpy.ops.render.render(write_still=True)
json.dump({'c':list(c),'S':S,'lo':lo,'hi':hi},open(A[0]+'.json','w'))
