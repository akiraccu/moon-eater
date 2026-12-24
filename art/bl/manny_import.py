import bpy,json,sys
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath="K:/art/data/manny.fbx",automatic_bone_orientation=False,use_anim=False)
for o in bpy.data.objects: print("OBJ",o.name,o.type,tuple(round(v,4) for v in o.scale),tuple(round(v,3) for v in o.rotation_euler),o.parent.name if o.parent else None, len(o.data.vertices) if o.type=='MESH' else '')
arm=[o for o in bpy.data.objects if o.type=='ARMATURE'][0]
print("ROOTS",[b.name for b in arm.data.bones if not b.parent])
for n in ["root","pelvis","spine_05","hand_r","thigh_l","head"]:
    b=arm.data.bones.get(n)
    if b: 
        M=arm.matrix_world@b.matrix_local; print("B",n,[round(v,4) for v in M.translation],[round(v,3) for v in M.to_quaternion()])
par={b.name:(b.parent.name if b.parent else None) for b in arm.data.bones}
json.dump(par,open("K:/art/data/parents.json","w"))
me=[o for o in bpy.data.objects if o.type=='MESH'][0]
print("MATS",[m.name for m in me.data.materials],"VG",len(me.vertex_groups))
import collections
use=collections.Counter()
for v in me.data.vertices:
    for g in v.groups:
        if g.weight>0.01: use[me.vertex_groups[g.group].name]+=1
print("USED",sorted(use))
import mathutils
bb=[me.matrix_world@v.co for v in me.data.vertices]
print("BB",[min(p[i] for p in bb) for i in range(3)],[max(p[i] for p in bb) for i in range(3)])
bpy.ops.wm.save_as_mainfile(filepath="K:/art/data/manny.blend")
