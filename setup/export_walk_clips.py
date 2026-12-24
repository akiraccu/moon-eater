"""Runs inside Unreal: bakes the mannequin's walk, jog and idle clips to the raw format the game reads.
One file per clip: frames x bones x (x, y, z, qx, qy, qz, qw) as 32-bit floats, 60 frames a second."""
import array, json, os
import unreal

OUT = os.environ["MOONEATER_ANIM"]
BASE = "/Game/Characters/Mannequins/Anims/Unarmed/"
POSE = unreal.AnimPoseExtensions
options = unreal.AnimPoseEvaluationOptions()
options.set_editor_property("should_retarget", False)

def source(name):
    if name == "idle_epic":
        return BASE + "MM_Idle"
    kind, _, way = name.partition("_")
    way = "_".join(w.capitalize() for w in way.split("_"))
    return f"{BASE}{kind.capitalize()}/MF_Unarmed_{kind.capitalize()}_{way}"

for clip in json.load(open(os.path.join(OUT, "loco.json"))):
    asset = unreal.load_asset(source(clip["name"]))
    if not asset:
        unreal.log_error("missing " + source(clip["name"])); continue
    length = asset.get_play_length(); frames = clip["N"]; data = array.array("f")
    if int(round(length * 60)) + 1 != frames:
        unreal.log_error(f"{clip['name']} has a different length in this Unreal version"); continue
    for i in range(frames):
        pose = POSE.get_anim_pose_at_time(asset, min(length, length * i / (frames - 1)), options)
        for bone in clip["bones"]:
            x = POSE.get_bone_pose(pose, bone, unreal.AnimPoseSpaces.LOCAL); t = x.translation; q = x.rotation
            data.extend((t.x, t.y, t.z, q.x, q.y, q.z, q.w))
    with open(os.path.join(OUT, clip["name"] + ".bin"), "wb") as f:
        data.tofile(f)
    unreal.log("made " + clip["name"])
