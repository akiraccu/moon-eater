import unreal,sys,os
EAL=unreal.EditorAssetLibrary
for n in sys.argv[1:]:
    snd=not(n.startswith("T_") or n.startswith("U_")); f="K:/art/data/%s/%s.%s"%("wav" if snd else "tex",n,"wav" if snd else "png")
    if not os.path.exists(f): f="K:/art/data/ui/%s.png"%n
    d="/Game/Duel/Snd" if snd else "/Game/Duel/Tex"; o=unreal.load_asset(d+"/"+n); keep={p:o.get_editor_property(p) for p in (("looping",) if snd else ("compression_settings","srgb","address_x","address_y","lod_group","mip_gen_settings","never_stream"))} if o else {}
    t=unreal.AssetImportTask(); t.filename=f; t.destination_path=d; t.destination_name=n; t.replace_existing=True; t.automated=True; t.save=False
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t]); a=unreal.load_asset(d+"/"+n)
    for k,v in keep.items(): a.set_editor_property(k,v)
    EAL.save_loaded_asset(a,False); unreal.log("REIMPORT "+n)
