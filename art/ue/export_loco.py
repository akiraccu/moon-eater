import unreal, json, array, os
out="K:/art/data/anim/"; APE=unreal.AnimPoseExtensions
names=json.load(open("K:/art/data/refpose.json"))["names"]
base="/Game/Characters/Mannequins/Anims/Unarmed/"
clips={}
for d in ["Fwd","Fwd_Left","Fwd_Right","Left","Right","Bwd","Bwd_Left","Bwd_Right"]:
    clips["walk_"+d.lower()]="Walk/MF_Unarmed_Walk_"+d; clips["jog_"+d.lower()]="Jog/MF_Unarmed_Jog_"+d
clips["idle_epic"]="MM_Idle"
opt=unreal.AnimPoseEvaluationOptions(); opt.set_editor_property("should_retarget",False)
man=[]
for k,p in clips.items():
    a=unreal.load_asset(base+p)
    if not a: unreal.log_error("missing "+p); continue
    L=a.get_play_length(); N=int(round(L*60))+1; buf=array.array('f')
    for i in range(N):
        ps=APE.get_anim_pose_at_time(a,min(L,L*i/(N-1)),opt)
        for n in names:
            x=APE.get_bone_pose(ps,n,unreal.AnimPoseSpaces.LOCAL); q=x.rotation; t=x.translation; buf.extend((t.x,t.y,t.z,q.x,q.y,q.z,q.w))
    buf.tofile(open(out+k+".bin","wb")); b=len(names)*7
    man.append(dict(name=k,N=N,T=L,loop=True,bones=names,ev=[],meta={},root=[buf[(N-1)*b+1]-buf[1],-(buf[(N-1)*b]-buf[0]),0]))
    unreal.log("CLIP %s N %d T %.3f root %s"%(k,N,L,man[-1]["root"]))
json.dump(man,open(out+"loco.json","w"))
