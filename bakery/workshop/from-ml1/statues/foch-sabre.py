# blender -b -P sabre.py -- solid.glb out.glb H : hangs the sabre at the rider's left hip (front = +y here, left = -x); metres at height H
import bpy,sys,math,numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree
A=sys.argv[sys.argv.index('--')+1:];H=float(A[2]);bpy.ops.wm.read_factory_settings(use_empty=True);bpy.ops.import_scene.gltf(filepath=A[0])
o=[x for x in bpy.context.scene.objects if x.type=='MESH'][0];bpy.context.view_layer.objects.active=o;o.select_set(True);bpy.ops.object.parent_clear(type='CLEAR_KEEP_TRANSFORM');bpy.ops.object.transform_apply()
P=np.array([v.co[:] for v in o.data.vertices]);lo,hi=P.min(0),P.max(0);k=H/(hi[2]-lo[2]);cy=(lo[1]+hi[1])/2
Y0,Z0,Y1,Z1=[float(v) for v in A[3:7]]   # hilt top and scabbard tip: along the horse (front +), height, metres
T=BVHTree.FromObject(o,bpy.context.evaluated_depsgraph_get());N=26;pts=[]
for i in range(N+1):
    t=i/N;y=Y0+(Y1-Y0)*t-0.10*math.sin(math.pi*t);z=Z0+(Z1-Z0)*t
    h=T.ray_cast(Vector((lo[0]-1,y/k+cy,z/k+lo[2])),Vector((1,0,0)))[0];pts.append([None if h is None else h.x*k,y,z])
xs=[p[0] for p in pts];print('SURF',[None if x is None else round(x,2) for x in xs][::3]);g=[x for x in xs if x is not None];xs=[x if x is not None else min(g) for x in xs]
# a stiff sabre: a straight line in x that clears the surface, touching it somewhere
best=None
for a in np.linspace(min(xs)-.4,max(xs),60):
    for b in np.linspace(min(xs)-.4,max(xs),60):
        l=[a+(b-a)*i/N for i in range(N+1)]
        if all(q<=x+.02 for q,x in zip(l,xs)):
            s=sum(x-q for q,x in zip(l,xs))
            if best is None or s<best[0]: best=(s,l)
L=best[1];print('LINE',round(L[0],2),round(L[-1],2),'gap',round(best[0]/N,3));C=[Vector((x,p[1],p[2])) for x,p in zip(L,pts)]
V=[];F=[]
def tube(c,r,n=8):
    b=len(V)
    for i,p in enumerate(c):
        d=(c[min(i+1,len(c)-1)]-c[max(i-1,0)]).normalized();u=d.cross(Vector((1,0,0))).normalized();w=d.cross(u)
        rr=r[i] if isinstance(r,list) else (r,r)
        for j in range(n): a=2*math.pi*j/n;V.append(p+u*math.cos(a)*rr[0]+w*math.sin(a)*rr[1])
    for i in range(len(c)-1):
        for j in range(n): F.append((b+i*n+j,b+i*n+(j+1)%n,b+(i+1)*n+(j+1)%n,b+(i+1)*n+j))
    F.append(tuple(b+j for j in range(n))[::-1]);F.append(tuple(b+(len(c)-1)*n+j for j in range(n)))
g=5                                                          # the first points are the grip
tube(C[:g],[(.042,.036)]*g);tube(C[g-1:],[(.062,.036)]*(N+1-g)+[(.045,.03)])
q=C[g-1];tube([q+Vector((0,-.13,0)),q,q+Vector((0,.13,0))],.03);  # guard
tube([q+Vector((0,.12,0)),(q+C[0])/2+Vector((0,.17,0)),C[0]+Vector((0,.07,.0)),C[0]],.02)  # knuckle bow
for i in (g+3,g+9): p=C[i];tube([p+Vector((-.005,0,-.03)),p+Vector((-.005,0,.03))],[(.075,.05)]*2);tube([p,p+Vector((.12,.12,.45 if i<12 else .7))],.018,6)  # rings, slings
m=bpy.data.meshes.new('s');m.from_pydata([(v.x/k,v.y/k+cy,v.z/k+lo[2]) for v in V],[],F);s=bpy.data.objects.new('s',m);bpy.context.collection.objects.link(s)
if o.data.materials: m.materials.append(o.data.materials[0])
bpy.ops.object.select_all(action='DESELECT');s.select_set(True);bpy.context.view_layer.objects.active=s;bpy.ops.object.mode_set(mode='EDIT');bpy.ops.mesh.select_all(action='SELECT');bpy.ops.mesh.normals_make_consistent();bpy.ops.object.mode_set(mode='OBJECT')
o.select_set(True);bpy.context.view_layer.objects.active=o;bpy.ops.object.join()
bpy.ops.export_scene.gltf(filepath=A[1],export_format='GLB')
S=bpy.context.scene;S.render.engine='BLENDER_WORKBENCH';S.render.resolution_x=460;S.render.resolution_y=480;S.display.shading.show_cavity=True;c=bpy.data.cameras.new('c');c.type='ORTHO';c.ortho_scale=(hi[2]-lo[2])*1.12;O=bpy.data.objects.new('c',c);S.collection.objects.link(O);S.camera=O;M=Vector(((lo[0]+hi[0])/2,cy,(lo[2]+hi[2])/2))
for n,a in (('l',180),('q',135)): d=Vector((math.cos(math.radians(a)),math.sin(math.radians(a)),0));O.location=M+d*5;O.rotation_euler=(-d).to_track_quat('-Z','Y').to_euler();S.render.filepath=f'/scratch/bh/pic/sabre-{n}.png';bpy.ops.render.render(write_still=True)
