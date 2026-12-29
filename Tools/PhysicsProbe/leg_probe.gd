extends SceneTree
# Isolated motor/constraint calibration. Pelvis is fixed: never a balance or gait test.
class FootSample extends RigidBody3D:
    var floor_rid: RID
    var contacts := 0
    var sampled := false
    func _integrate_forces(state: PhysicsDirectBodyState3D) -> void:
        contacts=0
        for i in range(state.get_contact_count()):
            if state.get_contact_collider(i)==floor_rid: contacts+=1
        sampled=true

var world: Node3D
var floor_rid: RID
var cases: Array=[]
var tick:=0
var trace: Array=[]
const FPS:=120
const TICKS:=960
const SEGMENTS: Array = [[0.73,0.09,0.42,10.0],[0.34,0.07,0.40,6.0],[0.09,0.07,0.30,2.0]]
const REST_FOOT=Quaternion(Vector3(0,0,1),-PI/2)

func _initialize():
    call_deferred("_start")

func _start():
    world=Node3D.new()
    root.add_child(world)
    var floor_body:=StaticBody3D.new()
    var c:=CollisionShape3D.new()
    var box:=BoxShape3D.new()
    box.size=Vector3(12,0.2,6)
    c.shape=box
    floor_body.position.y=-0.1
    floor_body.add_child(c)
    world.add_child(floor_body)
    floor_rid=floor_body.get_rid()
    # Both asymmetric conventions are tested because the backend joint sign must be measured.
    for i in range(3): build_case(i)
    physics_frame.connect(step)

func make_part(i: int, j: int) -> RigidBody3D:
    var body: RigidBody3D
    if j==2:
        var foot:=FootSample.new()
        foot.floor_rid=floor_rid
        foot.max_contacts_reported=16
        foot.contact_monitor=true
        body=foot
    else: body=RigidBody3D.new()
    body.name="Leg%d_%d"%[i,j]
    var desc: Array=SEGMENTS[j]
    body.mass=desc[3]
    body.linear_damp=0.35
    body.angular_damp=1.0
    body.can_sleep=false
    var mat:=PhysicsMaterial.new()
    mat.friction=0.8
    body.physics_material_override=mat
    var shape:=CapsuleShape3D.new()
    shape.radius=desc[1]
    shape.height=desc[2]
    var c:=CollisionShape3D.new()
    c.shape=shape
    body.add_child(c)
    var origin:=Vector3((i-1)*3.0,-0.02,0)
    body.transform=Transform3D(Basis(REST_FOOT) if j==2 else Basis.IDENTITY,origin+Vector3(0.07 if j==2 else 0.0,desc[0],0))
    world.add_child(body)
    return body

func hinge(a: PhysicsBody3D,b: RigidBody3D,anchor: Vector3,lo: float,hi: float) -> Array:
    var j:=Generic6DOFJoint3D.new()
    j.position=anchor
    j.rotation.y=-PI/2
    world.add_child(j)
    for axis in ["x","y","z"]:
        j.set("linear_limit_%s/enabled"%axis,true)
        j.set("linear_limit_%s/lower_distance"%axis,0.0)
        j.set("linear_limit_%s/upper_distance"%axis,0.0)
        j.set("angular_limit_%s/enabled"%axis,true)
        j.set("angular_limit_%s/lower_angle"%axis,deg_to_rad(lo) if axis=="x" else 0.0)
        j.set("angular_limit_%s/upper_angle"%axis,deg_to_rad(hi) if axis=="x" else 0.0)
    j.exclude_nodes_from_collision=true
    j.node_a=j.get_path_to(a)
    j.node_b=j.get_path_to(b)
    return [a,b,a.to_local(anchor),b.to_local(anchor)]

func build_case(i: int):
    var origin:=Vector3((i-1)*3.0,-0.02,0)
    var pelvis:=StaticBody3D.new()
    pelvis.position=origin+Vector3(0,0.94,0)
    world.add_child(pelvis)
    var thigh:=make_part(i,0)
    var shin:=make_part(i,1)
    var foot:=make_part(i,2)
    var lo: float=-50.0 if i==0 else (-85.0 if i==1 else -5.0)
    var hi: float=50.0 if i==0 else (5.0 if i==1 else 85.0)
    var joints=[hinge(pelvis,thigh,origin+Vector3(0,0.92,0),-55,55),
        hinge(thigh,shin,origin+Vector3(0,0.53,0),lo,hi),
        hinge(shin,foot,origin+Vector3(0,0.15,0),-35,35)]
    cases.append({"id":i,"origin":origin,"thigh":thigh,"shin":shin,"foot":foot,"joints":joints,"lo":lo,"hi":hi,
        "max_flex":-180.0,"min_flex":180.0,"max_clearance":0.0,"air_ticks":0,"max_gap":0.0,"finite":true,"plateaus":[]})

func target_flex(t: int) -> float:
    # 1 second settle; 4 plateaus with 0.3 s ramps, 1 second return.
    if t<120: return 0.0
    if t>=840: return 0.0
    var stage:=mini((t-120)/144,4)
    var values: Array=[0.0,30.0,60.0,80.0,30.0,0.0]
    var alpha:=clampf(float((t-120)%144)/36.0,0.0,1.0)
    return lerpf(values[stage],values[stage+1],alpha)

func planar_angle(body: RigidBody3D) -> float:
    # Downward vector of thigh/shin positive toward world +X.
    var d: Vector3=-body.basis.y
    return atan2(d.x,-d.y)

func signed_error(desired: float,actual: float) -> float:
    return wrapf(desired-actual,-PI,PI)

func step():
    tick+=1
    var flex:=target_flex(tick)
    var sample: Array=[]
    for c in cases:
        var thigh: RigidBody3D=c.thigh
        var shin: RigidBody3D=c.shin
        var foot: FootSample=c.foot
        var thigh_angle:=planar_angle(thigh)
        var shin_angle:=planar_angle(shin)
        var actual_flex:=rad_to_deg(wrapf(thigh_angle-shin_angle,-PI,PI))
        # Equal/opposite joint torques except hip reaction, which is held by the test fixture.
        var hip_goal:=deg_to_rad(flex*0.5)
        var hip_torque:=clampf(150.0*signed_error(hip_goal,thigh_angle)-12.0*thigh.angular_velocity.z,-160,160)
        var knee_torque:=clampf(150.0*signed_error(-deg_to_rad(flex),shin_angle-thigh_angle)-9.0*(shin.angular_velocity.z-thigh.angular_velocity.z),-160,160)
        var foot_axis: Vector3=foot.basis.y
        var foot_angle:=atan2(foot_axis.y,foot_axis.x)
        var ankle_torque:=clampf(65.0*signed_error(0.0,foot_angle)-6.0*foot.angular_velocity.z,-60,60)
        thigh.apply_torque(Vector3(0,0,hip_torque-knee_torque))
        shin.apply_torque(Vector3(0,0,knee_torque-ankle_torque))
        foot.apply_torque(Vector3(0,0,ankle_torque))
        var clearance: float=foot.position.y-0.07-0.08*absf(foot_axis.y)
        c.max_flex=maxf(c.max_flex,actual_flex)
        c.min_flex=minf(c.min_flex,actual_flex)
        c.max_clearance=maxf(c.max_clearance,clearance)
        if foot.sampled and foot.contacts==0 and clearance>0.02: c.air_ticks+=1
        for a in c.joints: c.max_gap=maxf(c.max_gap,a[0].to_global(a[2]).distance_to(a[1].to_global(a[3])))
        for b in [thigh,shin,foot]:
            if not b.position.is_finite() or not b.angular_velocity.is_finite(): c.finite=false
        if tick in [250,394,538,682,826,958]:
            c.plateaus.append({"tick":tick,"target_deg":flex,"actual_deg":actual_flex,"clearance_m":clearance,"floor_contacts":foot.contacts})
        var bodies: Array=[]
        for b in [thigh,shin,foot]:
            var p: Vector3=b.position-c.origin
            var a: Vector3=b.basis.y
            bodies.append([[p.x,p.z,p.y],[a.x,a.z,a.y]])
        sample.append({"target_deg":flex,"actual_deg":actual_flex,"clearance_m":clearance,"contacts":foot.contacts,"bodies":bodies})
    if tick%4==0: trace.append(sample)
    if tick>=TICKS:
        var results: Array=[]
        for c in cases:
            results.append({"id":c.id,"lo_deg":c.lo,"hi_deg":c.hi,"max_flex_deg":c.max_flex,"min_flex_deg":c.min_flex,"max_clearance_m":c.max_clearance,"air_ticks":c.air_ticks,"max_gap_m":c.max_gap,"finite":c.finite,"plateaus":c.plateaus})
        var out:=FileAccess.open("res://leg_probe_result.json",FileAccess.WRITE)
        out.store_string(JSON.stringify({"engine":Engine.get_version_info().string,"fps":FPS,"seconds":TICKS/float(FPS),"summary":results,"frames":trace}))
        out.close()
        print(JSON.stringify(results))
        quit()
