# blender -b -P trim.py -- spec.json : cuts stray pieces (boxes in the model's own metres, z up, as look.py prints) off textured GLBs, both levels; keeps the WebP picture
import bpy,sys,json,bmesh,os
for f,o,boxes,red,cut,*mid in json.load(open(sys.argv[sys.argv.index('--')+1])):   # red: also what is painted redder than that (a wooden wall behind); cut: everything below that height, closed
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=f); n=0
    for m in [x for x in bpy.context.scene.objects if x.type=='MESH']:
        bm=bmesh.new(); bm.from_mesh(m.data); W=m.matrix_world
        def hit(fc):
            c=W@fc.calc_center_median(); return any(all(b[k]<=c[k]<=b[k+3] for k in range(3)) for b in boxes)
        U=bm.loops.layers.uv.active; pic=None
        if red:
            im=next(n.image for n in m.data.materials[0].node_tree.nodes if n.type=='TEX_IMAGE'); import numpy as np
            w,h=im.size; pic=np.array(im.pixels[:]).reshape(h,w,4)
        def isred(fc):
            if pic is None: return False
            u=sum((l[U].uv for l in fc.loops),__import__('mathutils').Vector((0,0)))/len(fc.loops); p=pic[min(h-1,int(u.y%1*h)),min(w-1,int(u.x%1*w))]; return p[0]>red*max(p[2],.02) if red>0 else (p[0]+p[1]+p[2])/3>-red or p[2]>1.12*p[1]+.01 and p[0]>p[1]   # (red < 0: lighter than that, or purple: scraps of a dark bronze's background)
        d=[q for q in bm.faces if hit(q) or isred(q)]; n+=len(d); bmesh.ops.delete(bm,geom=d,context='FACES'); bmesh.ops.delete(bm,geom=[v for v in bm.verts if not v.link_faces],context='VERTS')
        if cut:
            I=W.inverted(); bmesh.ops.bisect_plane(bm,geom=bm.verts[:]+bm.edges[:]+bm.faces[:],plane_co=I@__import__('mathutils').Vector((0,0,cut)),plane_no=(I.to_3x3()@__import__('mathutils').Vector((0,0,1))).normalized(),clear_inner=True)
        bmesh.ops.remove_doubles(bm,verts=bm.verts[:],dist=1e-5); seen=set(); small=[]; lim=max(6,len(bm.faces)//150)   # crumbs
        for q in bm.faces:
            if q in seen: continue
            st=[q]; seen.add(q); c=[]
            while st:
                x=st.pop(); c.append(x)
                for e in x.edges:
                    for y in e.link_faces:
                        if y not in seen: seen.add(y); st.append(y)
            if len(c)<lim: small+=c
        n+=len(small); bmesh.ops.delete(bm,geom=small,context='FACES')
        b0=[e for e in bm.edges if e.is_boundary]; bmesh.ops.holes_fill(bm,edges=b0,sides=40)
        if mid:   # the rest back over the origin
            I=W.inverted(); P=[W@v.co for v in bm.verts]; V=__import__('mathutils').Vector; c=V(((min(p.x for p in P)+max(p.x for p in P))/2,(min(p.y for p in P)+max(p.y for p in P))/2,0))
            for v,p in zip(bm.verts,P): v.co=I@(p-c)
        bm.to_mesh(m.data); bm.free()
    os.makedirs(os.path.dirname(o),exist_ok=True); bpy.ops.export_scene.gltf(filepath=o,export_format='GLB',export_image_format='WEBP',export_image_quality=88,export_normals=True,export_tangents=False); print('TRIM',o,n)
