import unreal, json
out="K:/art/data/"
mesh=unreal.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple")
unreal.log("MESH %s"%mesh)
t=unreal.AssetExportTask(); t.object=mesh; t.filename=out+"manny.fbx"; t.automated=True; t.prompt=False; t.replace_identical=True
o=unreal.FbxExportOption(); o.level_of_detail=False; o.collision=False; o.vertex_color=False; t.options=o
t.exporter=unreal.SkeletalMeshExporterFBX(); unreal.log("EXPORT %s %s"%(unreal.Exporter.run_asset_export_task(t),t.errors))
APE=unreal.AnimPoseExtensions
sk=mesh.skeleton
def tr(x):
    q=x.rotation; p=x.translation; s=x.scale3d
    return [p.x,p.y,p.z,q.x,q.y,q.z,q.w,s.x]
pose=APE.get_reference_pose(sk)
names=[str(n) for n in APE.get_bone_names(pose)]
d={"names":names,"local":{},"world":{}}
for n in names:
    d["local"][n]=tr(APE.get_ref_bone_pose(pose,n,unreal.AnimPoseSpaces.LOCAL))
    d["world"][n]=tr(APE.get_ref_bone_pose(pose,n,unreal.AnimPoseSpaces.WORLD))
json.dump(d,open(out+"refpose.json","w"))
unreal.log("BONES %d"%len(names))
base="/Game/Characters/Mannequins/Anims/Unarmed/"
opt=unreal.AnimPoseEvaluationOptions()
for p in ["MM_Idle","Jog/MF_Unarmed_Jog_Fwd","Walk/MF_Unarmed_Walk_Fwd"]:
    a=unreal.load_asset(base+p); L=a.get_play_length(); N=int(round(L*15)); fr=[]
    for i in range(N+1):
        ps=APE.get_anim_pose_at_time(a,min(L,i/15.0),opt)
        fr.append({n:tr(APE.get_bone_pose(ps,n,unreal.AnimPoseSpaces.LOCAL)) for n in names})
    json.dump({"len":L,"fps":15,"frames":fr},open(out+p.split("/")[-1]+".json","w"))
    unreal.log("ANIM %s len %.3f"%(p,L))
