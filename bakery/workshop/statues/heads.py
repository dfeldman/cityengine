# blender -b -P heads.py -- yaw.json : raw masks -> heads.json (two levels, a unit high, ao per vertex) + a picture
import bpy,sys,json,math,numpy as np
from mathutils import Vector
exec(open('/scratch/bh/make.py').read().split('# Blender frame after import')[0].replace('S=json.load(open(sys.argv[-1]))','S=json.load(open(sys.argv[-1]))'))
out=[]
bpy.ops.wm.read_factory_settings(use_empty=True); sc=bpy.context.scene; show=[]
for k,p in enumerate(S):
    o=load(f'{B}/raw/{p["raw"]}.glb'); act(o); a=co(o); t=math.radians(p['yaw']); c,s=math.cos(t),math.sin(t); x,y=a[:,0].copy(),a[:,1].copy(); a[:,0]=c*x-s*y; a[:,1]=s*x+c*y
    th=math.radians(p.get('pitch',0)); c,s=math.cos(th),math.sin(th); y,z=a[:,1].copy(),a[:,2].copy(); a[:,1]=c*y-s*z; a[:,2]=s*y+c*z
    lo,hi=a.min(0),a.max(0); a-=[(lo[0]+hi[0])/2,lo[1],lo[2]]; a/=hi[2]-lo[2]; a[:,1]*=p.get('deep',1); print('HEAD',p['raw'],np.round(a.min(0),2),np.round(a.max(0),2)); put(o,a)
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.bisect(plane_co=(0,p['back'],0),plane_no=(0,1,0),clear_outer=True)
    if 'bot' in p: bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.bisect(plane_co=(0,0,p['bot']),plane_no=(0,0,-1),clear_outer=True)
    if 'top' in p: bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.bisect(plane_co=(0,0,p['top']),plane_no=(0,0,1),clear_outer=True)
    if 'hw' in p:
        for sg in (-1,1): bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.bisect(plane_co=(sg*p['hw'],0,0),plane_no=(sg,0,0),clear_outer=True)
    bpy.ops.object.mode_set(mode='OBJECT'); a=co(o); lo,hi=a.min(0),a.max(0); a-=[(lo[0]+hi[0])/2,p['back'],lo[2]]; a/=hi[2]-lo[2]; put(o,a); L=[]
    for n,tri in enumerate((1800,240)):
        act(o); bpy.ops.object.duplicate(); q=bpy.context.view_layer.objects.active; q.modifiers.new('t','TRIANGULATE'); m=q.modifiers.new('d','DECIMATE'); m.ratio=tri/sum(len(f.vertices)-2 for f in o.data.polygons); done(q); act(q)
        bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.quads_convert_to_tris(); bpy.ops.object.mode_set(mode='OBJECT'); q.data.shade_smooth()
        for h in bpy.data.objects: h.hide_render=h is not q
        at=q.data.color_attributes.new('ao','FLOAT_COLOR','POINT'); q.data.color_attributes.active_color=at; mt=bpy.data.materials.new('m'); mt.use_nodes=True; q.data.materials.clear(); q.data.materials.append(mt)
        sc.render.engine='CYCLES'; sc.cycles.samples=64; w=sc.world or bpy.data.worlds.new('w'); sc.world=w; w.light_settings.distance=.35; sc.render.bake.target='VERTEX_COLORS'; act(q); bpy.ops.object.bake(type='AO')
        ao=np.empty(len(q.data.vertices)*4); at.data.foreach_get('color',ao); ao=ao.reshape(-1,4)[:,0]; v=co(q); F=[list(f.vertices) for f in q.data.polygons]
        L.append({'v':[[round(1000*x[0]),round(1000*x[2]),round(-1000*x[1]),round(255*min(1,g))] for x,g in zip(v,ao)],'f':F}); print('  lod',n,len(v),len(F),round(float(ao.mean()),2),'x',v[:,0].min().round(2),v[:,0].max().round(2),'d',(-v[:,1].min()).round(2)); q.location=(k*.9,0,-n*1.1); show.append(q)
    o.hide_render=True; out.append(L); o.location=(0,50,0)
json.dump(out,open('/scratch/bh/heads.json','w'))
for h in bpy.data.objects: h.hide_render=h not in show
sc.render.engine='BLENDER_WORKBENCH'; sc.display.shading.light='STUDIO'; sc.display.shading.color_type='VERTEX'; cam=bpy.data.cameras.new('c'); cam.type='ORTHO'; cam.ortho_scale=.9*len(S); K=bpy.data.objects.new('c',cam); sc.collection.objects.link(K); sc.camera=K; K.location=(.45*(len(S)-1),-20,-.05); K.rotation_euler=(math.pi/2,0,0); sc.render.resolution_x=1300; sc.render.resolution_y=640; sc.render.filepath='/scratch/bh/heads.png'; bpy.ops.render.render(write_still=True)
