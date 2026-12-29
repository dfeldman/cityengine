# blender -b -P painted.py -- NAME:H:TRIS ... (ml1): a painted part -> out/part-NAME/part-NAME.lod0..2.glb, H m high, front as painted, one picture each (256, 128, 64)
import bpy, sys, os
B='/scratch/bh'
for a in sys.argv[sys.argv.index('--')+1:]:
    n,h,t=a.split(':'); h=float(h); t=int(t); o=f'{B}/out/part-{n}'; os.makedirs(o,exist_ok=True)
    for k,(tr,px) in enumerate(((t,256),(max(300,t//4),128),(120,64))):
        bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=f'{B}/props/painted/p-{n}-trel.glb')
        ms=[q for q in bpy.data.objects if q.type=='MESH']; bpy.context.view_layer.objects.active=ms[0]
        for q in ms: q.select_set(True)
        if len(ms)>1: bpy.ops.object.join()
        q=bpy.context.view_layer.objects.active; m=q.modifiers.new('w','WELD'); m.merge_threshold=1e-5; c=sum(len(p.vertices)-2 for p in q.data.polygons); d=q.modifiers.new('d','DECIMATE'); d.ratio=min(1,tr/c); d.use_collapse_triangulate=True
        for p in q.data.polygons: p.use_smooth=True
        for im in bpy.data.images:
            if im.size[0]>px: im.scale(px,px)
        for mt in bpy.data.materials:   # the colour only
            if mt.use_nodes:
                for l in list(mt.node_tree.links):
                    if l.to_socket.name in('Normal','Roughness','Metallic') and l.to_node.type=='BSDF_PRINCIPLED': mt.node_tree.links.remove(l)
        bpy.ops.export_scene.gltf(filepath=f'{o}/part-{n}.lod{k}.glb',export_apply=True,export_format='GLB',use_selection=True)
        print('PAINTED',n,k,c,tr)
