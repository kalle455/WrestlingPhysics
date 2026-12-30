extends "res://probe.gd"
# Calls the same WPStride.h used by the experimental Unreal pawn.
var process: Dictionary
var pipe: FileAccess
var trace: FileAccess
var schedule:="stride"
var pd:Array[Vector3]=[]

func _start():
    var program:="res://stride_driver.exe" if OS.get_name()=="Windows" else "res://stride_driver"
    process=OS.execute_with_pipe(ProjectSettings.globalize_path(program),[])
    if not process.has("stdio"):
        push_error("Compile stride_driver first")
        quit(2)
        return
    pipe=process.stdio
    var config:=pipe.get_line().strip_edges().split_floats(" ")
    if config.size()!=18:
        push_error("Unexpected controller configuration")
        quit(2)
        return
    for i in range(0,18,3):
        pd.append(Vector3(config[i],config[i+1],config[i+2]))
    trace=FileAccess.open("res://stride.csv",FileAccess.WRITE)
    trace.store_line("tick,mode,swing,landed,steps,aborts,peak,px,py,pz,vx,flx,frx,cl,cr,nl,nr,gl,gr,speed,fly,fry,vl,vr,settled,closing")
    if OS.get_cmdline_user_args().size()>1:
        schedule=OS.get_cmdline_user_args()[1]
    if schedule not in ["stride","stop"]:
        push_error("Use stride or stop")
        quit(2)
        return
    super._start()
    gait_speed=minf(gait_speed,.55)
    world.get_child(0).get_child(0).shape.size=Vector3(80,0.2,12)
    controller_profile=schedule

func build_case(mode:int):
    controller_profile="stepping_anatomical"
    super.build_case(mode)

func pack(a:Vector3)->String:
    return " %.9f %.9f %.9f" % [a.x,a.z,a.y]

func vec(a:PackedFloat64Array, i:int)->Vector3:
    return Vector3(a[i],a[i+2],a[i+1])

func sole(f:ContactFoot)->float:
    return f.position.y-.07-.08*absf(f.basis.y.y)

func motors(c:Dictionary):
    var b:Dictionary=c.bodies
    var pelvis:RigidBody3D=b.Pelvis
    var speed:=gait_speed if c.mode==2 and tick>=120 else 0.0
    if schedule=="stop" and (tick>=1080 and tick<1440 or tick>=2400):
        speed=0.0
    var msg:="%d %.17f %.6f" % [c.mode,1.0/120.0,speed]
    msg+=pack(pelvis.position)+pack(pelvis.linear_velocity)
    for foot:ContactFoot in [b.LFoot,b.RFoot]:
        msg+=pack(foot.position)+pack(foot.linear_velocity)
        msg+=" %.8f %.5f %d" % [sole(foot),foot.vertical_load_n,int(foot.floor_contacts>0)]
    pipe.store_line(msg)
    pipe.flush()
    var a:=pipe.get_line().split_floats(" ")
    if a.size()!=30:
        push_error("Driver error")
        quit(2)
        return
    trace.store_csv_line(PackedStringArray([
        tick,c.mode,a[1],a[2],a[3],a[4],a[5],
        pelvis.position.x-c.origin.x,pelvis.position.z,pelvis.position.y,pelvis.linear_velocity.x,
        b.LFoot.position.x-c.origin.x,b.RFoot.position.x-c.origin.x,sole(b.LFoot),sole(b.RFoot),
        b.LFoot.vertical_load_n,b.RFoot.vertical_load_n,int(b.LFoot.floor_contacts>0),
        int(b.RFoot.floor_contacts>0),speed,b.LFoot.position.z,b.RFoot.position.z,
        b.LFoot.linear_velocity.y,b.RFoot.linear_velocity.y,a[28],a[29]]))
    if tick==steps and c.mode==2:
        trace.close()
        pipe.close()
    var target:Dictionary=c.rests.duplicate()
    if a[1]>=0 and c.swing=="":
        c.step_starts+=1
    if a[2]>=0 or a[4]>c.step_aborts:
        c.swing=""
    c.ik_goal_valid=a[1]>=0
    if a[2]>=0:
        c.step_events.append([tick,"L" if a[2]==0 else "R","settled" if a[29] else "landed"])
    c.step_landings=int(a[3])
    c.step_aborts=int(a[4])
    if a[0]>0:
        pelvis.apply_central_force(vec(a,6))
        for j in range(2):
            var side: String=["L","R"][j]
            var arm:=a[27] if j==0 else -a[27]
            target[side+"UpperArm"]=Quaternion(Vector3.BACK,arm)
            target[side+"Forearm"]=Quaternion(Vector3.BACK,arm+.28)
            target[side+"Hand"]=target[side+"Forearm"]
            var k:=9+9*j
            var force:=vec(a,k)
            b[side+"Foot"].apply_central_force(force)
            pelvis.apply_central_force(-force)
            var plane:=Quaternion(Vector3.RIGHT,-a[k+8])
            target[side+"Thigh"]=plane*Quaternion(Vector3.BACK,a[k+6])
            target[side+"Shin"]=plane*Quaternion(Vector3.BACK,a[k+6]-a[k+7])
            if j==int(a[1]):
                c.swing=side+"Foot"
                c.ik_goal=vec(a,k+3)
                c.ik_samples+=1
                c.ik_error_sum+=b[c.swing].position.distance_to(c.ik_goal)
        for key in ["Pelvis","Chest"]:
            var body:RigidBody3D=b[key]
            var e:=error_rotation(c.rests[key],body.basis.get_rotation_quaternion())
            body.apply_torque((e*pd[4].x-body.angular_velocity*pd[4].y).limit_length(pd[4].z))
    for row in layout:
        if row.parent=="INDEX_NONE": continue
        var pa:RigidBody3D=b[row.parent]
        var ch:RigidBody3D=b[row.id]
        var want:Quaternion=pa.basis.get_rotation_quaternion()*target[row.parent].inverse()*target[row.id]
        var err:=error_rotation(want,ch.basis.get_rotation_quaternion())
        var gains:=pd[3]
        if row.id in ["Neck","Head"]:
            gains=pd[5]
        elif row.id in ["SpineLower","SpineMid","Chest"]:
            gains=pd[0]
        elif row.id in ["LThigh","RThigh","LShin","RShin"]:
            gains=pd[1]
        elif row.id in ["LFoot","RFoot"]:
            gains=pd[2]
        var tor:Vector3=(gains.x*err-gains.y*(ch.angular_velocity-pa.angular_velocity))*row.gain
        if row.id in HINGES:
            var hinge:Vector3=pa.basis*Vector3.BACK
            tor=hinge*tor.dot(hinge)
        tor=tor.limit_length(gains.z*row.gain)
        ch.apply_torque(tor)
        pa.apply_torque(-tor)
