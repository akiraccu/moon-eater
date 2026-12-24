import unreal, glob, os, sys
AT=unreal.AssetToolsHelpers.get_asset_tools(); EAL=unreal.EditorAssetLibrary
def task(f,dest):
    t=unreal.AssetImportTask(); t.filename=f.replace("\\","/"); t.destination_path=dest; t.destination_name=os.path.basename(f)[:-4]; t.replace_existing=True; t.automated=True; t.save=False; return t
tx=[task(f,"/Game/Duel/Tex") for f in glob.glob("K:/art/data/tex/*.png")]; wv=[task(f,"/Game/Duel/Snd") for f in glob.glob("K:/art/data/wav/*.wav")]
AT.import_asset_tasks(tx+wv)
C=unreal.TextureCompressionSettings; n=0
for t in tx:
    a=unreal.load_asset(t.destination_path+"/"+t.destination_name)
    if not a: unreal.log_error("no texture "+t.destination_name); continue
    m=t.destination_name; n+=1
    if m.endswith("_N"): a.set_editor_property("compression_settings",C.TC_NORMALMAP); a.set_editor_property("srgb",False); a.set_editor_property("lod_group",unreal.TextureGroup.TEXTUREGROUP_WORLD_NORMAL_MAP)
    elif m.endswith("_D") or m in ("T_Noise",): a.set_editor_property("srgb",False); a.set_editor_property("compression_settings",C.TC_DEFAULT if m!="T_Noise" else C.TC_VECTOR_DISPLACEMENTMAP)
    elif m in ("T_Fx","T_Trail"): a.set_editor_property("srgb",False); a.set_editor_property("address_x",unreal.TextureAddress.TA_CLAMP); a.set_editor_property("address_y",unreal.TextureAddress.TA_CLAMP)
    elif m in ("T_Petal","T_Blossom","T_Reed","T_Plume","T_Lily","T_Moon"): a.set_editor_property("address_x",unreal.TextureAddress.TA_CLAMP); a.set_editor_property("address_y",unreal.TextureAddress.TA_CLAMP)
    if m.startswith("U_"):
        a.set_editor_property("compression_settings",C.TC_EDITOR_ICON); a.set_editor_property("lod_group",unreal.TextureGroup.TEXTUREGROUP_UI); a.set_editor_property("mip_gen_settings",unreal.TextureMipGenSettings.TMGS_SHARPEN0 if hasattr(unreal.TextureMipGenSettings,"TMGS_SHARPEN0") else unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE); a.set_editor_property("filter",unreal.TextureFilter.TF_TRILINEAR); a.set_editor_property("address_x",unreal.TextureAddress.TA_CLAMP); a.set_editor_property("address_y",unreal.TextureAddress.TA_CLAMP)
    a.set_editor_property("never_stream",True)
LOOP=("mus_p1","mus_p1x","mus_p2","mus_p2x","mus_title","amb_lake","amb_eclipse"); k=0
for t in wv:
    a=unreal.load_asset(t.destination_path+"/"+t.destination_name)
    if not a: unreal.log_error("no wave "+t.destination_name); continue
    a.set_editor_property("looping",t.destination_name in LOOP); k+=1
EAL.save_directory("/Game/Duel/Tex",only_if_is_dirty=False,recursive=True); EAL.save_directory("/Game/Duel/Snd",only_if_is_dirty=False,recursive=True)
unreal.log("IMPORTED textures %d/%d waves %d/%d"%(n,len(tx),k,len(wv)))
