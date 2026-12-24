# blender -b -P cutbase.py -- in.glb out.glb zfrac : what stands below zfrac of the height goes, a flat skin closes the foot
import bpy,sys
A=sys.argv[sys.argv.index('--')+1:]; bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=A[0])
o=[x for x in bpy.data.objects if x.type=='MESH'][0]; bpy.context.view_layer.objects.active=o; o.select_set(True); bpy.ops.object.parent_clear(type='CLEAR_KEEP_TRANSFORM'); bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
z=[v.co.z for v in o.data.vertices]; c=min(z)+float(A[2])*(max(z)-min(z)); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.bisect(plane_co=(0,0,c),plane_no=(0,0,1),clear_inner=True,use_fill=False); bpy.ops.object.mode_set(mode='OBJECT')
for v in o.data.vertices: v.co.z-=c
for x in list(bpy.data.objects):
    if x is not o: bpy.data.objects.remove(x)
bpy.ops.export_scene.gltf(filepath=A[1],export_format='GLB',export_image_format='JPEG',export_jpeg_quality=88,export_yup=True); print('OK',len(o.data.polygons),[round(d,2) for d in o.dimensions])
