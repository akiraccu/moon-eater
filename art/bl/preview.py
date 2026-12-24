"""blender -b --python preview.py -- who view name1,name2 out.png [n]"""
import bpy,sys,json,math
import numpy as np
from mathutils import Matrix,Quaternion,Vector
a=sys.argv[sys.argv.index("--")+1:]; who,view,names,out=a[:4]; n=int(a[4]) if len(a)>4 else 9; names=names.split(",")
bpy.ops.wm.open_mainfile(filepath=f"K:/art/data/{who}.blend"); sc=bpy.context.scene
for o in list(bpy.data.objects):
    if o.type in('LIGHT','CAMERA'): bpy.data.objects.remove(o)
arm=bpy.data.objects["root"]; ob=bpy.data.objects[who]; man={m["name"]:m for m in json.load(open(f"K:/art/data/anim/{who}.json"))}
sw='SM_Katana' if who=='player' else 'SM_Odachi'; items=[sw]+(['SM_Saya'] if who=='boss' else [])
with bpy.data.libraries.load("K:/art/data/props.blend") as (f,t): t.objects=[i for i in items]
its={o.name:o for o in t.objects}; [sc.collection.objects.link(o) for o in its.values()]
for o in its.values(): o.hide_render=False; o.hide_viewport=False; o.color=(1,.35,.1,1) if o.name==sw else (.2,.5,1,1)
ob.color=(.62,.64,.68,1); 
bones=arm.data.bones; rest={b.name:b.matrix_local.copy() for b in bones}; AWi=arm.matrix_world.inverted()
def M(p,q): return Matrix.Translation(Vector((p[0],-p[1],p[2])))@Quaternion((q[3],-q[0],q[1],-q[2])).normalized().to_matrix().to_4x4()
sc.render.engine='BLENDER_WORKBENCH'; sh=sc.display.shading; sh.light='STUDIO'; sh.color_type='OBJECT' if who=='x' else 'MATERIAL'; sh.show_cavity=True; sh.show_shadows=True; sc.render.resolution_x=300; sc.render.resolution_y=360; sc.render.film_transparent=False
for m in bpy.data.materials: 
    if m.use_nodes:
        for x in m.node_tree.nodes:
            if x.type=='BSDF_PRINCIPLED' : 
                l=[k for k in m.node_tree.nodes if k.type=='MIX']; col=[s for s in l[0].inputs if s.name=='A' and s.type=='RGBA'][0].default_value if l else x.inputs['Base Color'].default_value; m.diffuse_color=tuple(min(1,c*1.5+.03) for c in col[:3])+(1,)
for nme in ('blade','blade_boss'): 
    if nme in bpy.data.materials: bpy.data.materials[nme].diffuse_color=(1,.45,.1,1)
w=sc.world or bpy.data.worlds.new('w'); sc.world=w; w.color=(.16,.17,.19)
gm=bpy.data.meshes.new('g'); L=[]; 
for i in range(-10,11): L+=[(i*.5,-5,0),(i*.5,5,0),(-5,i*.5,0),(5,i*.5,0)]
gm.from_pydata([tuple(q) for q in L],[(i,i+1) for i in range(0,len(L),2)],[]); pl=bpy.data.meshes.new('p'); pl.from_pydata([(-6,-6,-.004),(6,-6,-.004),(6,6,-.004),(-6,6,-.004)],[],[(0,1,2,3)]); po=bpy.data.objects.new('p',pl); sc.collection.objects.link(po); mt=bpy.data.materials.new('gr'); mt.diffuse_color=(.22,.23,.25,1); pl.materials.append(mt)
cam=bpy.data.objects.new('c',bpy.data.cameras.new('c')); sc.collection.objects.link(cam); sc.camera=cam; cam.data.lens=50
from os import makedirs; makedirs("K:/art/data/pv",exist_ok=True)
order=[b for b in bones]
for nm in names:
    m=man[nm]; A=np.fromfile(f"K:/art/data/anim/{nm}.bin",'<f4').reshape(m["N"],len(m["bones"]),7); idx={b:i for i,b in enumerate(m["bones"])}
    ts=m.get("pv") or np.linspace(0,m["N"]-1,n)
    if not m.get("loop"):   # sample densely around events
        ev=[e["t"]*60 for e in m["ev"] if e["e"]=="hit"]+[e["t1"]*60 for e in m["ev"] if e["e"]=="hit"]; 
        if ev: a0=max(min(ev)-9,1); b0=max(ev)+7; ts=np.concatenate([[0],np.linspace(a0,b0,n-3),[b0+(m["N"]-1-b0)*.4],[m["N"]-1]])
    for k,fr in enumerate(ts):
        fr=int(min(max(round(fr),0),m["N"]-1)); W={}
        for b in order:
            if b.name in idx and b.name!='root':
                v=A[fr,idx[b.name]]; des=M(v[:3],v[3:7]); pr=rest[b.parent.name].inverted()@rest[b.name] if b.parent else rest[b.name]
                arm.pose.bones[b.name].matrix_basis=pr.inverted()@des
        r=A[fr,0]; R=M(r[:3],r[3:7]); arm.matrix_world=Matrix.Scale(.01,4)@R; ob.matrix_parent_inverse=Matrix.Identity(4); ob.matrix_basis=Matrix.Scale(100,4); bpy.context.view_layer.update()
        for o,bn in zip(its.values(),('wpn_r','wpn_l')):
            pb=arm.pose.bones[bn]; o.matrix_world=arm.matrix_world@pb.matrix@Matrix.Scale(100,4)
        tgt=Vector((R.translation.x*.01,R.translation.y*.01,.92)); d={'f':Vector((-1.5,-3.6,.75)),'s':Vector((-4.0,-.4,.4)),'b':Vector((.9,3.8,1.1)),'t':Vector((-.4,-1.6,4.4)),'l':Vector((4.0,-.5,.4))}[view]; cam.location=tgt+d; cam.rotation_euler=(-d).to_track_quat('-Z','Y').to_euler(); sc.render.filepath=f"K:/art/data/pv/{nm}_{view}_{k:02d}.png"; bpy.ops.render.render(write_still=True)
print("DONE",len(names))
