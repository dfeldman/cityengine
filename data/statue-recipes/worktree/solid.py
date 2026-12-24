# blender -b -P solid.py -- in.glb out.glb voxel : Trellis's double shell -> one closed outer skin; then previews at eight yaws
import bpy,sys,bmesh,math,os
A=sys.argv[sys.argv.index('--')+1:]; bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=A[0]); ms=[o for o in bpy.context.scene.objects if o.type=='MESH']; o=ms[0]; bpy.context.view_layer.objects.active=o; o.select_set(True)
bpy.ops.object.parent_clear(type='CLEAR_KEEP_TRANSFORM'); bpy.ops.object.transform_apply()
import numpy as np, openvdb
h=float(A[2]); n=len(o.data.vertices); P=np.empty(n*3,'f'); o.data.vertices.foreach_get('co',P); P=P.reshape(-1,3); t=len(o.data.loop_triangles) or (o.data.calc_loop_triangles() or len(o.data.loop_triangles)); T=np.empty(t*3,'i'); o.data.loop_triangles.foreach_get('vertices',T); T=T.reshape(-1,3)
Q=np.concatenate([P,P[T].mean(1),(P[T[:,0]]+P[T[:,1]])/2,(P[T[:,1]]+P[T[:,2]])/2]); PAD=8; lo=P.min(0)-PAD*h; ij=np.floor((Q-lo)/h).astype(int); N=ij.max(0)+PAD+1; occ=np.zeros(N,bool); occ[tuple(ij.T)]=True
def grow(a):
    b=a.copy()
    for ax in range(3):
        s0=[slice(None)]*3; s1=[slice(None)]*3; s0[ax]=slice(1,None); s1[ax]=slice(None,-1); b[tuple(s0)]|=a[tuple(s1)]; b[tuple(s1)]|=a[tuple(s0)]
    return b
G=int(A[3]) if len(A)>3 else 3; d=occ
for _ in range(G): d=grow(d)
cnt=np.zeros(N,'i1')
for ax in range(3):
    cnt+=np.logical_or.accumulate(d,ax); cnt+=np.flip(np.logical_or.accumulate(np.flip(d,ax),ax),ax)
sol=(cnt>=5)|d; k=sol.astype('f')
for _ in range(3):
    for ax in range(3): k=.25*np.roll(k,1,ax)+.5*k+.25*np.roll(k,-1,ax)
out=~((k>.5)|d)
for _ in range(G): out=grow(out)
out&=~occ
f=(~out).astype('f'); print('PART',N,'solid',f.mean())
for _ in range(2):
    for ax in range(3): f=.25*np.roll(f,1,ax)+.5*f+.25*np.roll(f,-1,ax)
g=openvdb.FloatGrid(); g.copyFromArray(.5-f); g.transform=openvdb.createLinearTransform(h); v,q=g.convertToQuads(0.0); v=v+lo+h/2
me=bpy.data.meshes.new('solid'); me.from_pydata(v.tolist(),[],q.tolist()); me.update(); bpy.data.objects.remove(o); o=bpy.data.objects.new('solid',me); bpy.context.scene.collection.objects.link(o)
bm=bmesh.new(); bm.from_mesh(me); 
if bm.calc_volume(signed=True)<0: bmesh.ops.reverse_faces(bm,faces=bm.faces[:])
bm.to_mesh(me); print('PART',len(v),bm.calc_volume(signed=True)); bm.free()
bpy.context.view_layer.objects.active=o; o.select_set(True); o.data.materials.clear()
s=o.modifiers.new('s','SMOOTH'); s.factor=.5; s.iterations=2; bpy.ops.object.modifier_apply(modifier='s')
if len(o.data.polygons)>150000: d=o.modifiers.new('d','DECIMATE'); d.ratio=150000/len(o.data.polygons); bpy.ops.object.modifier_apply(modifier='d')
bpy.ops.object.shade_smooth(); bpy.ops.export_scene.gltf(filepath=A[1],export_format='GLB')
sc=bpy.context.scene; sc.render.engine='CYCLES'; sc.cycles.device='CPU'; sc.cycles.samples=12; sc.cycles.use_denoising=False; sc.render.threads_mode='FIXED'; sc.render.threads=5   # the processor only: ml1's card may be lent out
w=bpy.data.worlds.new('w'); sc.world=w; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(.35,.37,.42,1); su=bpy.data.objects.new('s',bpy.data.lights.new('s','SUN')); su.data.energy=3; su.rotation_euler=(.9,0,-.6); sc.collection.objects.link(su); PIC=A[5] if len(A)>5 else '/scratch/bh/pic3'; os.makedirs(PIC,exist_ok=True)
sc.render.resolution_x=260; sc.render.resolution_y=360; sc.view_settings.view_transform='Standard'
c=bpy.data.objects.new('c',bpy.data.cameras.new('c')); sc.collection.objects.link(c); sc.camera=c; c.data.type='ORTHO'; c.data.ortho_scale=1.15*max(o.dimensions); c.rotation_euler=(math.pi/2,0,0)
b=[o.matrix_world@__import__('mathutils').Vector(k) for k in o.bound_box]; mid=sum(b,__import__('mathutils').Vector())/8; c.location=(mid.x,mid.y-5,mid.z); piv=bpy.data.objects.new('p',None); sc.collection.objects.link(piv); piv.location=mid; bpy.context.view_layer.update(); o.parent=piv; o.matrix_parent_inverse=piv.matrix_world.inverted()
for y in [0]+[int(k) for k in A[4].split(",")]: piv.rotation_euler=(0,0,math.radians(y)); sc.render.filepath=f'{PIC}/y{y:03d}.png'; bpy.ops.render.render(write_still=True)
