# blender -b -P pav.py -- spec.json : [in, out, cutLow, cutHigh, colourOf|null] keeps the part between two heights, closes the cut, sets it to height 1 standing on 0 with its middle over the origin, colour levelled to another model's
import bpy,sys,json,bmesh,os,numpy as np
from mathutils import Vector as V
def load(f):
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=f); m=[x for x in bpy.context.scene.objects if x.type=='MESH']; im=next(n.image for n in m[0].data.materials[0].node_tree.nodes if n.type=='TEX_IMAGE'); return m,im
def mean(im):
    a=np.array(im.pixels[:]).reshape(-1,4)[:,:3]; k=a.sum(1)>.12; return a[k].mean(0)
for f,o,lo,hi,col in json.load(open(sys.argv[sys.argv.index('--')+1])):
    want=mean(load(col)[1]) if col else None
    ms,im=load(f); P=[]
    for m in ms:
        bm=bmesh.new(); bm.from_mesh(m.data); W=m.matrix_world; I=W.inverted(); no=(I.to_3x3()@V((0,0,1))).normalized()
        for z,up in((lo,False),(hi,True)):
            if z is None: continue
            bmesh.ops.bisect_plane(bm,geom=bm.verts[:]+bm.edges[:]+bm.faces[:],plane_co=I@V((0,0,z)),plane_no=no,clear_inner=not up,clear_outer=up)
            top=[e for e in bm.edges if e.is_boundary and all(abs((W@v.co).z-z)<1e-4 for v in e.verts)]; r=bmesh.ops.triangle_fill(bm,edges=top,use_beauty=True)
        bm.to_mesh(m.data); bm.free(); P+=[W@v.co for v in m.data.vertices]
    a=[min(p[k] for p in P) for k in range(3)]; b=[max(p[k] for p in P) for k in range(3)]; s=1/(b[2]-a[2]); c=V(((a[0]+b[0])/2,(a[1]+b[1])/2,a[2])); print('PAV',o,'scale',round(1/s,4),'centre',[round(x,3) for x in c],'size',[round((b[k]-a[k])*s,3) for k in range(3)])
    for m in ms:
        W=m.matrix_world; I=W.inverted()
        for v in m.data.vertices: v.co=I@((W@v.co-c)*s)
    if want is not None:
        g=want/mean(im); a=np.array(im.pixels[:]).reshape(-1,4); a[:,:3]=np.clip(a[:,:3]*g,0,1); im.pixels[:]=a.ravel().tolist(); im.update(); im.pack(); print('PAV gain',g)
    bpy.ops.export_scene.gltf(filepath=o,export_format='GLB',export_image_format='WEBP',export_image_quality=88,export_normals=True,export_tangents=False)
