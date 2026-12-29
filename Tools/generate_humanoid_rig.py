"""Generate an original 180 cm humanoid armature and segmented skin in Blender 4.3.
Run: blender -b --factory-startup --python Tools/generate_humanoid_rig.py -- Art/Rig
"""
import bpy
import json
import sys
from pathlib import Path
from mathutils import Vector

out = Path(sys.argv[sys.argv.index("--") + 1]).resolve()
out.mkdir(parents=True, exist_ok=True)
bpy.ops.object.select_all(action="SELECT")
bpy.ops.object.delete(use_global=False)
spec = []
def bone(name, parent, head, tail, radius=0.0):
    spec.append(dict(name=name,parent=parent,head=head,tail=tail,radius=radius))

bone("root",None,(0,0,0),(0,0,.12))
bone("pelvis","root",(0,0,.94),(0,0,1.04),.115)
bone("spine_01","pelvis",(0,0,1.04),(0,0,1.15),.12)
bone("spine_02","spine_01",(0,0,1.15),(0,0,1.29),.14)
bone("spine_03","spine_02",(0,0,1.29),(0,0,1.43),.16)
bone("neck_01","spine_03",(0,0,1.43),(0,0,1.58),.055)
bone("head","neck_01",(0,0,1.58),(0,0,1.79),.095)
bone("jaw","head",(0,-.045,1.63),(0,-.09,1.59),.022)
for side, sign in (("l",1),("r",-1)):
    def add(name,parent,head,tail,radius=0):
        def flip(p): return (sign*p[0],p[1],p[2])
        bone(name+"_"+side,parent,flip(head),flip(tail),radius)
    add("clavicle","spine_03",(.035,0,1.43),(.19,0,1.43),.035)
    add("upperarm","clavicle_"+side,(.19,0,1.43),(.46,0,1.43),.052)
    add("lowerarm","upperarm_"+side,(.46,0,1.43),(.71,0,1.43),.038)
    add("hand","lowerarm_"+side,(.71,0,1.43),(.81,0,1.43),.037)
    for digit,dy,length in (("thumb",-.038,.070),("index",-.018,.085),("middle",.007,.095),("ring",.027,.085),("pinky",.047,.065)):
        start=(.77 if digit=="thumb" else .802,dy,1.43)
        parent="hand_"+side
        for i,portion in enumerate((.42,.34,.24),1):
            end=(start[0]+length*portion,start[1]-(.012 if digit=="thumb" else 0),start[2])
            name=f"{digit}_{i:02d}"
            add(name,parent,start,end,.008 if digit!="pinky" else .006)
            parent=name+"_"+side
            start=end
    add("thigh","pelvis",(.10,0,.96),(.10,-.009,.51),.078)
    add("calf","thigh_"+side,(.10,-.009,.51),(.10,0,.095),.052)
    add("foot","calf_"+side,(.10,0,.095),(.10,-.15,.048),.043)
    add("ball","foot_"+side,(.10,-.15,.048),(.10,-.185,.045),.022)
    for i,dx in enumerate((-.031,-.014,.003,.020,.034),1):
        p=(.10+dx,-.175,.04)
        for seg in (1,2):
            end=(p[0],p[1]-(.025 if i==1 else .018),.035)
            name=f"toe_{i:02d}_{seg:02d}"
            parent="ball_"+side if seg==1 else f"toe_{i:02d}_01_{side}"
            add(name,parent,p,end,.008 if i==1 else .006)
            p=end
arm_data=bpy.data.armatures.new("WP_HumanoidSkeleton")
arm=bpy.data.objects.new("WP_HumanoidRig",arm_data)
bpy.context.collection.objects.link(arm)
bpy.context.view_layer.objects.active=arm
arm.select_set(True)
arm.show_in_front=True
bpy.ops.object.mode_set(mode="EDIT")
for s in spec:
    b=arm_data.edit_bones.new(s["name"])
    b.head=s["head"]; b.tail=s["tail"]
    if s["parent"]:
        b.parent=arm_data.edit_bones[s["parent"]]
        b.use_connect=(b.head-b.parent.tail).length < 0.00001
    if s["name"]=="root": b.use_deform=False
bpy.ops.object.mode_set(mode="OBJECT")
# Original segmented proxy skin; each segment is rigidly weighted to its own bone.
parts=[]
for s in spec:
    if s["radius"]<=0: continue
    start,end=Vector(s["head"]),Vector(s["tail"])
    delta=end-start
    bpy.ops.mesh.primitive_uv_sphere_add(segments=12,ring_count=8,location=(start+end)/2)
    obj=bpy.context.object
    obj.name="Proxy_"+s["name"]
    r=s["radius"]
    obj.scale=(r,r,delta.length/2+r*.35)
    obj.rotation_mode="QUATERNION"
    obj.rotation_quaternion=delta.to_track_quat("Z","Y")
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    group=obj.vertex_groups.new(name=s["name"])
    group.add(list(range(len(obj.data.vertices))),1.0,"REPLACE")
    parts.append(obj)
bpy.ops.object.select_all(action="DESELECT")
for p in parts:p.select_set(True)
bpy.context.view_layer.objects.active=parts[0]
bpy.ops.object.join()
mesh=bpy.context.object
mesh.name="WP_HumanoidProxy"
mesh.parent=arm
mod=mesh.modifiers.new("Skeleton","ARMATURE");mod.object=arm
bpy.ops.object.select_all(action="DESELECT")
arm.select_set(True);mesh.select_set(True);bpy.context.view_layer.objects.active=arm
bpy.context.scene.unit_settings.system="METRIC"
bpy.context.scene.unit_settings.scale_length=1.0
bpy.ops.wm.save_as_mainfile(filepath=str(out/"WP_Humanoid.blend"))
bpy.ops.export_scene.fbx(filepath=str(out/"WP_Humanoid.fbx"),use_selection=True,
    object_types={"ARMATURE","MESH"}, add_leaf_bones=False, bake_anim=False,
    axis_forward="-Y",axis_up="Z",apply_unit_scale=True)
(out/"WP_Humanoid.bones.json").write_text(json.dumps(spec,indent=2)+"\n")
print("BONES:",len(spec),"VERTICES:",len(mesh.data.vertices),"WEIGHT_GROUPS:",len(mesh.vertex_groups))
assert len(arm_data.bones)==len(spec)
assert len(mesh.vertex_groups)==len(spec)-1
