# blender -b -P make.py -- spec.json : raw meshes -> game GLBs (cleaned, back cut, placed, baked occlusion colour, two levels)
import bpy,bmesh,sys,json,math,os,numpy as np
from mathutils import Vector,Matrix
S=json.load(open(sys.argv[-1])); B='/scratch/bh'
def load(f):
    before=set(bpy.data.objects); bpy.ops.import_scene.gltf(filepath=f); o=[x for x in bpy.data.objects if x not in before and x.type=='MESH']
    bpy.ops.object.select_all(action='DESELECT')
    for x in o: x.select_set(True)
    bpy.context.view_layer.objects.active=o[0]
    if len(o)>1: bpy.ops.object.join()
    q=bpy.context.view_layer.objects.active; bpy.ops.object.parent_clear(type='CLEAR_KEEP_TRANSFORM'); bpy.ops.object.transform_apply(location=True,rotation=True,scale=True); return q
def co(o): a=np.empty(len(o.data.vertices)*3); o.data.vertices.foreach_get('co',a); return a.reshape(-1,3)
def put(o,a): o.data.vertices.foreach_set('co',a.ravel()); o.data.update()
def uv(o,tex):   # xatlas: no two faces share a texel (Blender's projection lays an arm over the drape behind it)
    import subprocess
    m=o.data; F=np.empty(len(m.polygons)*3,int); m.polygons.foreach_get('vertices',F); U=os.environ.get('UVDIR','/scratch/bh'); np.savez(U+'/uv_in.npz',v=co(o),f=F.reshape(-1,3),t=tex)
    subprocess.run(['/home/dfeldman/assetkit/tools/img2glb/.venv/bin/python','/scratch/bh/uvx.py'],check=True); u=np.load(U+'/uv_out.npy')
    for l in list(m.uv_layers): m.uv_layers.remove(l)
    m.uv_layers.new(name='UV').data.foreach_set('uv',u.astype(np.float32).ravel())
def act(o):
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o
def mesh(name,v,f):
    m=bpy.data.meshes.new(name); m.from_pydata(v,[],f); m.validate(); bm=bmesh.new(); bm.from_mesh(m); bmesh.ops.recalc_face_normals(bm,faces=bm.faces); bm.to_mesh(m); bm.free(); o=bpy.data.objects.new(name,m); bpy.context.scene.collection.objects.link(o); return o
def prim(op,**k): op(**k); return bpy.context.view_layer.objects.active
def done(o): act(o); bpy.ops.object.convert(target='MESH'); bpy.ops.object.transform_apply(location=True,rotation=True,scale=True); return o
def tube(pts,r,bev=3):
    c=bpy.data.curves.new('t','CURVE'); c.dimensions='3D'; c.bevel_depth=1; c.bevel_resolution=bev; sp=c.splines.new('POLY'); sp.points.add(len(pts)-1)
    for i,p in enumerate(pts): sp.points[i].co=(*p,1); sp.points[i].radius=r[i] if hasattr(r,'__len__') else r
    c.use_fill_caps=True; o=bpy.data.objects.new('t',c); bpy.context.scene.collection.objects.link(o); return done(o)
def scroll(cx,y,cz,R,turns,a0,sg,r0=.09,r1=.05):   # a volute in the wall's plane
    n=26; return tube([(cx+sg*R*(1-.8*i/n)*math.cos(a0+2*math.pi*turns*i/n),y,cz+R*(1-.8*i/n)*math.sin(a0+2*math.pi*turns*i/n)) for i in range(n+1)],[r0+(r1-r0)*i/n for i in range(n+1)])
def ball(p,r,sc=(1,1,1)): o=prim(bpy.ops.mesh.primitive_uv_sphere_add,segments=14,ring_count=9,radius=r,location=p); o.scale=sc; return done(o)
def lion(x,y,z,r):   # the mascaron: a face in a mane of locks
    q=[ball((x,y,z),r,(.9,.8,1.05)),ball((x,y-r*.75,z-r*.3),r*.42,(1,.8,.75))]
    for i in range(12): a=2*math.pi*i/12; q.append(ball((x+r*1.05*math.cos(a),y+.02,z+r*1.15*math.sin(a)),r*.36,(1,.9,1.1)))
    return q
def shield(cz,hw,hh,bulge,y0):   # an oval cartouche: a bulged face with a rolled rim (y0: how far its rim stands before the wall)
    nx,nr=48,10; v=[(0,-y0-bulge,cz)]; f=[]
    egg=lambda a:(hw*math.cos(a)*(1+.10*math.sin(a)),hh*math.sin(a))
    for j in range(1,nr+1):
        t=j/nr
        for i in range(nx): ex,ez=egg(2*math.pi*i/nx); v.append((ex*t,-y0-bulge*(1-t*t),cz+ez*t))
    b=len(v)
    for i in range(nx): ex,ez=egg(2*math.pi*i/nx); v.append((ex,.1,cz+ez))
    for i in range(nx): f.append((0,1+(i+1)%nx,1+i))
    for j in range(nr):
        A=1+j*nx; Bb=1+(j+1)*nx if j<nr-1 else b
        for i in range(nx): f.append((A+i,A+(i+1)%nx,Bb+(i+1)%nx,Bb+i))
    rim=tube([(egg(2*math.pi*i/48)[0],-y0,cz+egg(2*math.pi*i/48)[1]) for i in range(49)],.055)
    return [mesh('sh',v,f),rim]
def web():   # the arches' V-shaped iron web over the pier, and its shoe
    P=[(-3.7,4.55),(-3.7,1.0),(-.75,-.12),(.75,-.12),(3.7,1.0),(3.7,4.55)]; n=len(P); v=[(x,-.10,z) for x,z in P]+[(x,.12,z) for x,z in P]
    o=[mesh('web',v,[tuple(range(n))]+[(i,i+n,(i+1)%n+n,(i+1)%n) for i in range(n)])]
    for a,b in ((1,2),(4,3)): o.append(tube([(P[a][0],-.12,P[a][1]+.05),(P[b][0],-.12,P[b][1]+.05)],.06,1))
    for x,w,z0,z1 in ((0,.75,-.32,-.12),(0,.55,-.5,-.3)):
        q=prim(bpy.ops.mesh.primitive_cube_add,size=1,location=(x,-.12,(z0+z1)/2)); q.scale=(2*w,.55,z1-z0); o.append(done(q))
    return o
def text(t,x,z,size,y,sx=1.0):
    c=bpy.data.curves.new('x','FONT'); c.body=t; c.size=size; c.extrude=.05; c.bevel_depth=.012; c.align_x='CENTER'; c.align_y='CENTER'; o=bpy.data.objects.new('x',c); bpy.context.scene.collection.objects.link(o); o.location=(x,y,z); o.rotation_euler=(math.pi/2,0,0); o.scale=(sx,1,1); return done(o)
def socle():   # the rider's faceted bronze socle: a flaring six-sided block with pointed leaves, on a thin bronze foot
    def prismoid(rings,n,rot=0):
        v=[(r*math.cos(rot+2*math.pi*i/n),r*math.sin(rot+2*math.pi*i/n),z) for r,z in rings for i in range(n)]; f=[(j*n+i,j*n+(i+1)%n,(j+1)*n+(i+1)%n,(j+1)*n+i) for j in range(len(rings)-1) for i in range(n)]
        return mesh('s',v,f+[tuple(range(n))[::-1],tuple(range(len(v)-n,len(v)))])
    o=[prismoid([(.78,0),(.78,.16)],4,math.pi/4),prismoid([(.50,.16),(.56,.9),(.50,1.42),(.40,1.55)],6)]
    for i in range(6):
        a=2*math.pi*(i+.5)/6; c,t=(math.cos(a),math.sin(a)),(-math.sin(a),math.cos(a)); P=lambda r,s,z:(c[0]*r+t[0]*s,c[1]*r+t[1]*s,z)
        v=[P(.42,-.24,.2),P(.42,.24,.2),P(.60,-.30,.95),P(.60,.30,.95),P(.74,0,1.12),P(.60,0,.2),P(.48,-.22,1.3),P(.48,.22,1.3)]; o.append(mesh('leaf',v,[(0,5,4,2),(5,1,3,4),(2,4,6),(4,3,7),(6,4,7),(0,2,6),(1,7,3)]))
    return o
def bossRF():
    o=web()+shield(1.72,.80,1.45,.30,.18)
    o+=[text('R',.12,1.68,1.55,-.44,.85),text('F',-.16,1.70,1.75,-.50,.62)]
    for sg in (-1,1):
        o+=[scroll(sg*.38,-.30,3.28,.26,1.2,-.6,sg),scroll(sg*.62,-.22,.42,.24,1.1,.9,sg)]
        for i in range(9): t=i/8; o.append(ball((sg*(.18+.62*t),-.36+.10*t,3.12-1.0*t**1.6-.12*math.sin(math.pi*t)),.10-.025*abs(t-.5),(1,.8,1.15)))   # the laurel garland
        for z in (.75,.42): o.append(ball((sg*.33,-.36,z),.055))
    o+=[ball((0,-.24,3.45),.42,(1,.45,.95)),ball((0,-.36,3.62),.16),ball((0,-.2,.30),.42,(1.15,.5,.42))]
    o+=[scroll(2.35,-.22,.98,.42,1.3,2.2,-1,.12,.07)]
    return o
def bossNautes():
    o=web()+shield(1.62,.86,1.38,.32,.18)
    hull=[(-.42+.84*i/12,-.50+.10*abs(i/6-1)**2,1.42-.20*math.sin(math.pi*i/12)+.12*(abs(i/6-1)**3)) for i in range(13)]
    o+=[tube(hull,[.05+.08*math.sin(math.pi*i/12) for i in range(13)]),tube([(0,-.52,1.4),(0,-.50,2.2)],.028)]
    n=8; v=[(x*(.95-.3*j/n),-.52-.10*math.sin(math.pi*j/n)*(1-x*x/.12),1.55+.55*j/n) for j in range(n+1) for x in (-.33,-.17,0,.17,.33)]; o.append(mesh('sail',v,[(j*5+i,j*5+i+1,j*5+i+6,j*5+i+5) for j in range(n) for i in range(4)]))
    for i in range(5): o.append(tube([(-.3+.15*i,-.50,1.33),(-.36+.15*i,-.50,1.12)],.018,1))
    o+=[tube([(-.5+.1*i,-.42+.12*abs(i/5-1),1.02+.05*math.sin(i*1.9)) for i in range(11)],.03)]
    for x in (-.4,-.2,0,.2,.4): o.append(ball((x,-.42+.1*abs(x),2.42),.05,(.8,.7,1.3)))   # the chief's lilies
    for k,(z,r) in enumerate(((3.05,.36),(3.22,.31),(3.38,.26))): q=prim(bpy.ops.mesh.primitive_torus_add,major_radius=r,minor_radius=.085,location=(0,-.30,z),rotation=(.25,.1*(-1)**k,0)); o.append(done(q))
    o+=lion(0,-.34,3.80,.22)+[ball((0,-.24,2.95),.34,(1.1,.6,.7))]
    for sg in (-1,1): o+=[scroll(sg*.55,-.25,.42,.26,1.15,.8,sg),scroll(sg*.24,-.30,.12,.17,1.0,1.4,-sg,.07,.04)]
    # the furled sail and its spar at the left, the coil of rope at the right
    o+=[tube([(-3.35,-.26,1.45),(-2.2,-.40,1.92),(-1.2,-.42,2.12)],[.15,.19,.19]),tube([(-3.0,-.26,1.75),(-2.8,-.34,1.25),(-2.55,-.32,1.0),(-2.35,-.28,1.3)],[.12,.22,.2,.1])]
    for k in range(5): q=prim(bpy.ops.mesh.primitive_torus_add,major_radius=.30-.02*k,minor_radius=.06,location=(3.0+.03*k,-.20-.07*k,1.75-.03*k),rotation=(math.pi/2+.15*(-1)**k,.25*k,0)); q.scale=(.8,1.3,1); o.append(done(q))
    rng=np.random.default_rng(3)
    for k in range(16): t=k/15; x0=.75+1.7*t; o.append(tube([(x0+.05*rng.normal(),-.18-.42*math.sin(math.pi*u),.62+.40*t*t-.02*k%3*.02+.55*(u-.5)+.05*rng.normal()) for u in np.linspace(0,1,7)],[.05,.075,.09,.09,.085,.07,.05],2))
    for k in range(9): o.append(tube([(.7+1.8*u,-.5-.10*math.sin(math.pi*u)+.02*rng.normal(),.36+.07*k+.45*u*u+.03*rng.normal()) for u in np.linspace(0,1,10)],.04,1))
    o+=[ball((1.75,-.28,.62),.62,(1.35,.75,.62)),ball((2.45,-.24,1.0),.40,(.9,.8,1.0))]
    for sg in (-1,1):
        for k in range(5): o.append(tube([(sg*(.35+.12*k),-.42,.62+.05*k),(sg*(.55+.16*k),-.50,.40+.10*k),(sg*(.62+.22*k),-.44,.12+.13*k)],[.05,.09,.02]))
    o+=[tube([(3.0,-.26,1.5),(2.95,-.3,1.1),(3.05,-.26,.85)],[.08,.09,.05]),tube([(2.95,-.25,1.9),(2.92,-.27,2.55)],[.13,.10])]
    return o
# Blender frame after import: x right, z up, front towards -y
for sp in S:
    bpy.ops.wm.read_factory_settings(use_empty=True); sc=bpy.context.scene; parts=[]
    for p in sp['parts']:
        o=load(f'{B}/raw/{p["raw"]}.glb'); act(o)
        bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.remove_doubles(threshold=1e-5); bpy.ops.object.mode_set(mode='OBJECT')
        if len(o.data.polygons)>400000: q=o.modifiers.new('d','DECIMATE'); q.ratio=400000/len(o.data.polygons); bpy.ops.object.modifier_apply(modifier='d')   # Trellis's millions
        bm=bmesh.new(); bm.from_mesh(o.data)   # loose crumbs away
        left=set(bm.verts); isl=[]
        while left:
            st=[left.pop()]; g=[st[0]]
            while st:
                v=st.pop()
                for e in v.link_edges:
                    w=e.other_vert(v)
                    if w in left: left.discard(w); st.append(w); g.append(w)
            isl.append(g)
        nk=len(isl); big=max(len(g) for g in isl); bmesh.ops.delete(bm,geom=[v for g in isl if len(g)<big*.02 for v in g],context='VERTS'); bm.to_mesh(o.data); bm.free()
        a=co(o); lo,hi=a.min(0),a.max(0)
        if 'yaw' in p: 
            t=math.radians(p['yaw']); c,s=math.cos(t),math.sin(t); x,y=a[:,0].copy(),a[:,1].copy(); a[:,0]=c*x-s*y; a[:,1]=s*x+c*y; lo,hi=a.min(0),a.max(0)
        # unit box -> metres: w,h given; the depth as h scales it times 'deep'
        a-=[(lo[0]+hi[0])/2,hi[1],lo[2]]; k=p['h']/(hi[2]-lo[2]); kx=p['w']/(hi[0]-lo[0]) if 'w' in p else k
        a*=[kx,k*p.get('deep',1),k]
        if p.get('shear'): a[:,1]+=p['shear']*(p['h']-a[:,2])      # feet that stand out: laid back against the wall (metres per metre below the top)
        if p.get('back') is not None:                                # what lies more than `back` m behind the front goes: sunk in the wall
            f=a[:,1].min(); a[:,1]-=f+p['back']                      # the wall's face at y=0, the relief before it (-y)
        if p.get('centre'): q=a[a[:,2]<.35]; a[:,:2]-=(q[:,:2].min(0)+q[:,:2].max(0))/2
        a+=[p.get('x',0),-p.get('y',0),p.get('z',0)]; put(o,a)
        if p.get('cut'):   # false growths: boxes in metres, taken out
            bm=bmesh.new(); bm.from_mesh(o.data); bmesh.ops.delete(bm,geom=[v for v in bm.verts if any(all(l<=c<=h for c,l,h in zip(v.co,b[0],b[1])) for b in p['cut'])],context='VERTS'); bm.to_mesh(o.data); bm.free()
        if p.get('back') is not None:
            act(o); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.bisect(plane_co=(0,sp.get('sink',.12),0),plane_no=(0,1,0),clear_outer=True); bpy.ops.object.mode_set(mode='OBJECT')
        parts.append(o)
    if sp.get('boss'):
        for q in {'RF':bossRF,'nautes':bossNautes,'socle':socle}[sp['boss']]():
            parts.append(q)
    bpy.ops.object.select_all(action='DESELECT')
    for o in parts: o.select_set(True)
    bpy.context.view_layer.objects.active=parts[0]
    if len(parts)>1: bpy.ops.object.join()
    hi=bpy.context.view_layer.objects.active; hi.data.materials.clear(); hi.data.shade_smooth()
    a=co(hi); print('SIZE',sp['id'],np.round(a.min(0),2),np.round(a.max(0),2),len(hi.data.polygons)); out=f'{B}/out/{sp["id"]}'; os.makedirs(out,exist_ok=True)
    for n,(tri,tex) in enumerate(sp.get('lods',[(24000,1024),(6000,512)])):
        act(hi); bpy.ops.object.duplicate(); o=bpy.context.view_layer.objects.active; m=o.modifiers.new('d','DECIMATE'); m.ratio=min(1,tri/len(hi.data.polygons)); bpy.ops.object.modifier_apply(modifier='d')
        bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.delete_loose(); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.quads_convert_to_tris(); bpy.ops.object.mode_set(mode='OBJECT'); uv(o,tex); o.data.shade_smooth()
        im=bpy.data.images.new(f'ao{n}',tex,tex); mt=bpy.data.materials.new(sp['id']); mt.use_nodes=True; nt=mt.node_tree; t=nt.nodes.new('ShaderNodeTexImage'); t.image=im; nt.nodes.active=t; o.data.materials.clear(); o.data.materials.append(mt)
        sc.render.engine='CYCLES'; sc.cycles.device='CPU'; sc.render.threads_mode='FIXED'; sc.render.threads=6; sc.cycles.samples=48; w=sc.world or bpy.data.worlds.new('w'); sc.world=w; w.light_settings.distance=sp.get('ao',.7); sc.render.bake.margin=8; sc.render.bake.use_selected_to_active=False
        hi.hide_render=True; o.hide_render=False; act(o); bpy.ops.object.bake(type='AO')
        px=np.array(im.pixels[:]).reshape(tex,tex,4); ao=np.clip(px[...,:3].mean(-1),0,1); ao=np.median(np.stack([np.roll(ao,(i,j),(0,1)) for i in (-3,-1,0,1,3) for j in (-3,-1,0,1,3)]),0) if sp.get('median') else ao; z=sp['ao_floor']+(1-sp['ao_floor'])*ao**sp.get('ao_pow',1.0)
        c0,c1=np.array(sp['dark']),np.array(sp['colour']); col=c0+(c1-c0)*z[...,None]      # sRGB: crevice colour -> face colour
        if sp.get('gold'):   # gilded pieces: balls given in metres, baked as a mask
            at=o.data.color_attributes.new('g','FLOAT_COLOR','POINT'); q=co(o); g=np.zeros(len(q))
            for bx,by,bz,br in sp['gold']: g=np.maximum(g,np.clip((br-np.linalg.norm(q-[bx,by,bz],axis=1))/.04+.5,0,1))
            for a_,b_,br in sp.get('goldrod',[]): A_,B_=np.array(a_),np.array(b_); tt=np.clip(((q-A_)@(B_-A_))/((B_-A_)@(B_-A_)),0,1); g=np.maximum(g,(np.linalg.norm(q-(A_+tt[:,None]*(B_-A_)),axis=1)<br)*1.)
            at.data.foreach_set('color',np.repeat(g,4).astype(np.float32)); i2=bpy.data.images.new('g',tex,tex,float_buffer=True,is_data=True); n2=nt.nodes.new('ShaderNodeTexImage'); n2.image=i2; nt.nodes.active=n2; em=nt.nodes.new('ShaderNodeEmission'); av=nt.nodes.new('ShaderNodeVertexColor'); av.layer_name='g'; mo=nt.nodes['Material Output']; old=mo.inputs[0].links[0].from_socket; nt.links.new(av.outputs[0],em.inputs[0]); nt.links.new(em.outputs[0],mo.inputs[0]); bpy.ops.object.bake(type='EMIT'); nt.links.new(old,mo.inputs[0]); G2=np.array(i2.pixels[:]).reshape(tex,tex,4)[...,:1]; g0,g1=np.array([.24,.15,.05]),np.array(sp.get('goldc',[.72,.52,.22])); col=col*(1-G2)+(g0+(g1-g0)*z[...,None])*G2; o.data.color_attributes.remove(at)
        # weather: broad, faint
        rng=np.random.default_rng(5); g=rng.random((17,17)); u=np.linspace(0,15.99,tex); i=u.astype(int); fr=(u-i); G=(g[i][:,i]*(1-fr)[None,:]+g[i][:,i+1]*fr[None,:])*(1-fr)[:,None]+(g[i+1][:,i]*(1-fr)[None,:]+g[i+1][:,i+1]*fr[None,:])*fr[:,None]
        col*=(1+sp.get('mottle',.06)*(G-.5)*2)[...,None]; px[...,:3]=np.clip(col,0,1); px[...,3]=1; im.pixels[:]=px.ravel(); im.file_format='JPEG'; im.filepath_raw=f'{out}/t{n}.jpg'; im.save()
        nt.links.new(t.outputs[0],nt.nodes['Principled BSDF'].inputs['Base Color']); nt.nodes['Principled BSDF'].inputs['Roughness'].default_value=.85; nt.nodes['Principled BSDF'].inputs['Metallic'].default_value=0
        act(o); bpy.ops.export_scene.gltf(filepath=f'{out}/{sp["id"]}.lod{n}.glb',export_format='GLB',use_selection=True,export_yup=True,export_image_format='JPEG',export_jpeg_quality=88,export_normals=True,export_materials='EXPORT',export_vertex_color='NONE'); print('LOD',n,len(o.data.polygons),os.path.getsize(f'{out}/{sp["id"]}.lod{n}.glb'))
        bpy.data.objects.remove(o)
