import unreal, glob, os
AT=unreal.AssetToolsHelpers.get_asset_tools(); EAL=unreal.EditorAssetLibrary
def task(f,dest,name,skel):
    ui=unreal.FbxImportUI(); ui.import_mesh=True; ui.import_materials=False; ui.import_textures=False; ui.import_animations=False; ui.import_as_skeletal=skel; ui.automated_import_should_detect_type=False
    ui.mesh_type_to_import=unreal.FBXImportType.FBXIT_SKELETAL_MESH if skel else unreal.FBXImportType.FBXIT_STATIC_MESH
    d=ui.skeletal_mesh_import_data if skel else ui.static_mesh_import_data
    d.set_editor_property("vertex_color_import_option",unreal.VertexColorImportOption.REPLACE); d.set_editor_property("normal_import_method",unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    if skel:
        ui.create_physics_asset=False; d.set_editor_property("use_t0_as_ref_pose",False); d.set_editor_property("import_morph_targets",False)
    else:
        d.set_editor_property("combine_meshes",True); d.set_editor_property("auto_generate_collision",False); d.set_editor_property("build_nanite",False); d.set_editor_property("generate_lightmap_u_vs",False)
    t=unreal.AssetImportTask(); t.filename=f; t.destination_path=dest; t.destination_name=name; t.replace_existing=True; t.automated=True; t.save=True; t.options=ui; return t
ts=[task("K:/art/data/%s.fbx"%n,"/Game/Duel/Fighters","SK_"+n.capitalize(),True) for n in ("player","boss")]
ts+=[task(f.replace("\\","/"),"/Game/Duel/Props",os.path.basename(f)[:-4],False) for f in glob.glob("K:/art/data/props/*.fbx")]
AT.import_asset_tasks(ts)
for t in ts:
    for p in t.imported_object_paths:
        a=unreal.load_asset(p)
        if isinstance(a,unreal.StaticMesh):
            b=a.get_bounding_box(); unreal.log("SM %s size %s mats %s verts %d"%(a.get_name(),(b.max-b.min),[str(m.material_slot_name) for m in a.static_materials],unreal.EditorStaticMeshLibrary.get_number_verts(a,0) if hasattr(unreal,"EditorStaticMeshLibrary") else -1))
        elif isinstance(a,unreal.SkeletalMesh):
            b=a.get_bounds(); unreal.log("SK %s ext %s org %s mats %s"%(a.get_name(),b.box_extent,b.origin,[str(m.get_editor_property("material_slot_name")) for m in a.materials]))
        else: unreal.log("OTHER %s"%a)
EAL.save_directory("/Game/Duel")
# numeric ref pose check
import json
for n in ("player","boss"):
    m=unreal.load_asset("/Game/Duel/Fighters/SK_"+n.capitalize()); APE=unreal.AnimPoseExtensions; pose=APE.get_reference_pose(m.skeleton); R=json.load(open("K:/art/data/refpose.json")); B=json.load(open("K:/art/data/%s_bones.json"%n)); worst=(0,"");wq=(0,"")
    ns=[str(x) for x in APE.get_bone_names(pose)]; unreal.log("%s bones %d first %s"%(n,len(ns),ns[:3]))
    for k in ns:
        w=APE.get_ref_bone_pose(pose,k,unreal.AnimPoseSpaces.WORLD); p=w.translation; q=w.rotation
        if k in R["world"]:
            r=R["world"][k]; e=max(abs(p.x-r[0]),abs(p.y-r[1]),abs(p.z-r[2])); d=1-abs(q.x*r[3]+q.y*r[4]+q.z*r[5]+q.w*r[6])
        elif k in B: r=B[k]; e=max(abs(p.x-r["t"][0]),abs(p.y-r["t"][1]),abs(p.z-r["t"][2])); d=1-abs(q.x*r["q"][0]+q.y*r["q"][1]+q.z*r["q"][2]+q.w*r["q"][3])
        else: unreal.log("extra bone "+k); continue
        if e>worst[0]: worst=(e,k)
        if d>wq[0]: wq=(d,k)
        s=w.scale3d
        if abs(s.x-1)>.001: unreal.log("SCALE %s %s"%(k,s)); break
    unreal.log("REFCHECK %s pos err %.4f %s rot err %.6f %s"%(n,worst[0],worst[1],wq[0],wq[1]))
