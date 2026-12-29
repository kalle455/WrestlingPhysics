extends SceneTree
# Diagnostic only: a separate GodotPhysics recreation of the capsule geometry.
# Never an Unreal/Chaos test; angular limits are approximate rather than identical.
# Direct-state samples are produced by the physics solver, not by a height query.
class ContactFoot extends RigidBody3D:
    var floor_rid: RID
    var floor_contacts := 0
    var vertical_load_n := 0.0
    var ready_sample := false
    var saturated := false
    var force_threshold_n := 25.0
    var support_filtered := false
    var good_ticks := 0
    var bad_ticks := 0
    func _integrate_forces(state: PhysicsDirectBodyState3D) -> void:
        floor_contacts=0
        vertical_load_n=0.0
        saturated=state.get_contact_count()>=max_contacts_reported
        for i in range(state.get_contact_count()):
            if state.get_contact_collider(i)==floor_rid:
                floor_contacts+=1
                # Magnitude of vertical component of solver impulse per step.
                vertical_load_n+=absf(state.get_contact_impulse(i).y)/maxf(state.step,0.000001)
        # Small time hysteresis: two loaded ticks to engage, three misses to release.
        if floor_contacts>0 and vertical_load_n>=force_threshold_n:
            good_ticks+=1
            bad_ticks=0
            if good_ticks>=2: support_filtered=true
        else:
            good_ticks=0
            bad_ticks+=1
            if bad_ticks>=3: support_filtered=false
        ready_sample=true

var world: Node3D
var floor_rid: RID
var contact_mode := "height"
var load_threshold_n := 25.0
var contact_frames: Array=[]
var ik_frames: Array=[]
var layout: Array
var cases: Array = []
var frames: Array = []
var tick := 0
var motor_multiplier := 1.0
var controller_profile := "baseline"
var steps := 600
var anchor_gain := 600.0
var transfer_ratio := 0.8
var disturbance := 0.0
var gait_speed := 1.8
var step_trigger := 0.11
const STEP_DURATION := 0.38
const HINGES := ["LShin","RShin","LForearm","RForearm"]

func _initialize():
    call_deferred("_start")

func v(a: Array) -> Vector3:
    return Vector3(float(a[0]), float(a[2]), float(a[1])) * 0.01

func _start():
    if OS.get_cmdline_user_args().size() > 0:
        motor_multiplier = clampf(float(OS.get_cmdline_user_args()[0]), 0.1, 30.0)
    if OS.get_cmdline_user_args().size() > 1:
        controller_profile = OS.get_cmdline_user_args()[1]
    if OS.get_cmdline_user_args().size() > 2:
        steps = int(clampf(float(OS.get_cmdline_user_args()[2]),1.0,30.0)*120)
    if OS.get_cmdline_user_args().size() > 3:
        anchor_gain = clampf(float(OS.get_cmdline_user_args()[3]),0.0,2000.0)
    if OS.get_cmdline_user_args().size() > 4:
        disturbance = clampf(float(OS.get_cmdline_user_args()[4]),0.0,65.0)
    if OS.get_cmdline_user_args().size() > 5:
        gait_speed = clampf(float(OS.get_cmdline_user_args()[5]),0.0,1.8)
    if OS.get_cmdline_user_args().size() > 6:
        step_trigger = clampf(float(OS.get_cmdline_user_args()[6]),0.04,0.2)
    if OS.get_cmdline_user_args().size() > 7:
        contact_mode=OS.get_cmdline_user_args()[7]
    if contact_mode not in ["height","contact","loaded","filtered","settled"]:
        push_error("Unknown contact mode")
        quit(2)
        return
    if OS.get_cmdline_user_args().size() > 8:
        load_threshold_n=clampf(float(OS.get_cmdline_user_args()[8]),0.0,200.0)
    if OS.get_cmdline_user_args().size() > 9:
        transfer_ratio=clampf(float(OS.get_cmdline_user_args()[9]),0.5,0.95)
    layout = JSON.parse_string(FileAccess.get_file_as_string("res://layout.json"))
    world = Node3D.new()
    root.add_child(world)
    var floor_body := StaticBody3D.new()
    var ground_shape := CollisionShape3D.new()
    var box := BoxShape3D.new()
    box.size = Vector3(28,0.2,12)
    ground_shape.shape = box
    floor_body.position.y = -0.1
    floor_body.add_child(ground_shape)
    world.add_child(floor_body)
    floor_rid=floor_body.get_rid()
    for mode in range(3):
        build_case(mode)
    physics_frame.connect(step)

func build_case(mode: int):
    var origin := Vector3((mode-1)*6.0,0.02,0)
    var bodies: Dictionary = {}
    var rests: Dictionary = {}
    var anchors: Array = []
    for row in layout:
        var body: RigidBody3D
        if row.id in ["LFoot","RFoot"]:
            var foot:=ContactFoot.new()
            foot.floor_rid=floor_rid
            foot.force_threshold_n=load_threshold_n
            foot.max_contacts_reported=16
            foot.contact_monitor=true
            body=foot
        else:
            body=RigidBody3D.new()
        body.name = "C%d_%s" % [mode,row.id]
        body.mass = row.mass
        body.linear_damp = 0.35
        body.angular_damp = 1.0
        body.can_sleep = false
        var mat := PhysicsMaterial.new()
        mat.friction = 0.8
        body.physics_material_override = mat
        var shape := CapsuleShape3D.new()
        shape.radius = row.r*0.01
        shape.height = row.h*0.02
        var col := CollisionShape3D.new()
        col.shape = shape
        body.add_child(col)
        var basis := Basis.IDENTITY
        if row.axis==0: basis=Basis(Vector3(0,0,1),-PI/2)
        elif row.axis==1: basis=Basis(Vector3(1,0,0),PI/2)
        body.transform = Transform3D(basis,origin+v(row.center))
        world.add_child(body)
        bodies[row.id]=body
        rests[row.id]=basis.get_rotation_quaternion()
    for row in layout:
        if row.parent=="INDEX_NONE": continue
        var parent: RigidBody3D=bodies[row.parent]
        var child: RigidBody3D=bodies[row.id]
        var anchor=origin+v(row.anchor)
        var j:=Generic6DOFJoint3D.new()
        j.name="J%d_%s" % [mode,row.id]
        j.position=anchor
        if row.id in HINGES: j.rotation.y=-PI/2
        world.add_child(j)
        for axis in ["x","y","z"]:
            j.set("linear_limit_%s/enabled" % axis,true)
            j.set("linear_limit_%s/lower_distance" % axis,0.0)
            j.set("linear_limit_%s/upper_distance" % axis,0.0)
            j.set("angular_limit_%s/enabled" % axis,true)
            var a: float
            if row.id in HINGES: a=deg_to_rad(50.0) if axis=="x" else 0.0
            else: a=deg_to_rad(float(row.limits[["x","y","z"].find(axis)]))
            j.set("angular_limit_%s/lower_angle" % axis,-a)
            j.set("angular_limit_%s/upper_angle" % axis,a)
            if controller_profile in ["stepping_anatomical","stepping_anatomical_ankle","stepping_anatomical70","stepping_anatomical60"] and row.id in ["LShin","RShin"] and axis=="x":
                # Sign calibrated with leg_probe.gd (GodotPhysics3D, not Chaos).
                j.set("angular_limit_x/lower_angle",deg_to_rad(-5.0))
                j.set("angular_limit_x/upper_angle",deg_to_rad(70.0 if controller_profile=="stepping_anatomical70" else (60.0 if controller_profile=="stepping_anatomical60" else 85.0)))
        j.exclude_nodes_from_collision=true
        j.node_a=j.get_path_to(parent)
        j.node_b=j.get_path_to(child)
        anchors.append([parent,child,parent.to_local(anchor),child.to_local(anchor)])
    cases.append({"mode":mode,"origin":origin,"bodies":bodies,"rests":rests,"anchors":anchors,
        "max_gap":0.0,"min_chest_up":1.0,"final_chest_up":1.0,"finite":true,"min_pelvis":100.0,"final_pelvis":0.0,"displacement":0.0,"max_displacement":0.0,"swing":"","swing_start":Vector3.ZERO,"swing_target":Vector3.ZERO,"swing_tick":0,"cooldown":0,"step_starts":0,"step_landings":0,"step_aborts":0,"max_capture_error":0.0,"shift_until":0,"lost_contact":0,"step_events":[],"last_landed":"","ik_goal_valid":false,"ik_goal":Vector3.ZERO,"ik_samples":0,"ik_error_sum":0.0,"ik_max_lateral_error":0.0,"ik_max_lateral_residual":0.0,"landing_ticks":0,"landing_attempts":0,"landing_damped_ticks":0,"stance_ik_ticks":0,"transfer_share_sum":0.0,"transfer_samples":0,"transfer_diagnostics":{"samples":0,"contact_ok":0,"weight_ok":0,"share_ok":0,"capture_ok":0,"all_ok":0,"max_ready_streak":0,"min_capture_distance_m":10.0,"max_capture_distance_m":0.0},"transfer_trace":[],"landing_trace":[],"landing_diagnostics":{"samples":0,"contact_ok":0,"position_ok":0,"velocity_ok":0,"all_ok":0,"max_ready_streak":0,"max_horizontal_error_m":0.0},"retarget_ticks":0,"max_retarget_delta_m":0.0,"swing_assist_ticks":0,"airborne_ticks":0,"airborne_streak":0,"max_airborne_streak":0,"max_air_clearance_m":0.0,"airborne_landings":0,"knee_stats":{"min_deg":180.0,"max_deg":-180.0,"swing_max_deg":-180.0,"swing_samples":0},"lift_ticks":0,"max_lift_force_n":0.0,"landing_motion":[],"filtered_stance_n":0.0,"filtered_total_n":0.0,"max_stance_share":0.0,"load_releases":0,"contact_stats":{"samples":0,"height_only":0,"contact_only":0,"both":0,"neither":0,"loaded_samples":0,"contact_saturated":0,"total_load_n":0.0,"peak_load_n":0.0,"no_support_ticks":0,"upright_ticks":0}})

func error_rotation(wanted: Quaternion, actual: Quaternion) -> Vector3:
    var q: Quaternion=(wanted*actual.inverse()).normalized()
    if q.w<0: q=Quaternion(-q.x,-q.y,-q.z,-q.w)
    var angle:=q.get_angle()
    if angle<0.00001: return Vector3.ZERO
    return q.get_axis()*angle

func height_grounded(body: RigidBody3D) -> bool:
    # Foot capsule bottom estimate, not the Unreal raycast implementation.
    return body.position.y - (0.07+0.08*abs(body.basis.y.y)) < 0.035 and body.linear_velocity.y < 0.8

func grounded(body: RigidBody3D) -> bool:
    if contact_mode=="height" or (contact_mode=="settled" and tick<=24):
        return height_grounded(body)
    var foot:=body as ContactFoot
    if foot==null or not foot.ready_sample:
        return false
    if contact_mode in ["filtered","settled"]:
        return foot.support_filtered
    if contact_mode=="loaded":
        return foot.floor_contacts>0 and foot.vertical_load_n>=load_threshold_n
    return foot.floor_contacts>0

func landing_grounded(body: RigidBody3D) -> bool:
    # Grace-period support is for stability control only, never a confirmed landing.
    if contact_mode=="height": return height_grounded(body)
    var foot:=body as ContactFoot
    return foot!=null and foot.ready_sample and foot.floor_contacts>0

func sample_contacts(c: Dictionary) -> Array:
    var stats: Dictionary=c.contact_stats
    var data: Array=[]
    var upright: bool=c.bodies.Pelvis.position.y>=0.55
    var any_ground:=false
    for side in ["LFoot","RFoot"]:
        var foot: ContactFoot=c.bodies[side]
        var height:=height_grounded(foot)
        var measured:=foot.floor_contacts>0
        var loaded:=measured and foot.vertical_load_n>=load_threshold_n
        data.append([height,measured,loaded,foot.vertical_load_n,foot.ready_sample,grounded(foot)])
        if grounded(foot): any_ground=true
        if not foot.ready_sample: continue
        stats.samples+=1
        if height and measured: stats.both+=1
        elif height: stats.height_only+=1
        elif measured: stats.contact_only+=1
        else: stats.neither+=1
        if loaded: stats.loaded_samples+=1
        if foot.saturated: stats.contact_saturated+=1
        stats.total_load_n+=foot.vertical_load_n
        stats.peak_load_n=maxf(stats.peak_load_n,foot.vertical_load_n)
    if upright:
        stats.upright_ticks+=1
        if not any_ground: stats.no_support_ticks+=1
    return data

# Diagnostics: horizontal capture point for a constant-height inverted pendulum.
# Not a full balance proof; feet are force-driven, never teleported.
func flat(a: Vector3) -> Vector3:
    return Vector3(a.x,0.0,a.z)

# Capsule footprint approximation, not a measured centre of pressure.
func foot_patch_distance(point: Vector3, foot: RigidBody3D) -> float:
    var center:=flat(foot.position)
    var axis:=flat(foot.basis.y)*0.08
    var nearest:=Geometry3D.get_closest_point_to_segment(point,center-axis,center+axis) if axis.length_squared()>0.000001 else center
    return maxf(0.0,point.distance_to(nearest)-0.07)

# Bounded adaptive foot-center target in fixed world heading (flat test floor).
func adaptive_foot_target(pelvis: Vector3, stance: Vector3, capture: Vector3, side: String, moving: bool) -> Vector3:
    var wish:=flat(pelvis)+Vector3(clampf(capture.x-pelvis.x+0.07,0.06,0.18) if moving else clampf(capture.x-pelvis.x,-0.12,0.12),0,0)
    wish.z=stance.z+(-0.20 if side=="LFoot" else 0.20)
    wish=flat(pelvis)+(wish-flat(pelvis)).limit_length(0.30)
    wish.y=0.075
    return wish

func plan_step(c: Dictionary, moving: bool, g_l: bool, g_r: bool):
    var b: Dictionary=c.bodies
    var pelvis: RigidBody3D=b.Pelvis
    var shift_profile:=controller_profile in ["stepping_shift","stepping_load","stepping_ik","stepping_ik_load","stepping_spatial","stepping_spatial_load","stepping_stance","stepping_capture","stepping_capture_filtered","stepping_adaptive","stepping_adaptive_assist","stepping_microstep","stepping_microstep_assist","stepping_lift_probe","stepping_anatomical","stepping_anatomical_ankle","stepping_anatomical70","stepping_anatomical60"]
    var load_profile:=controller_profile in ["stepping_load","stepping_ik_load","stepping_spatial_load","stepping_stance","stepping_capture","stepping_capture_filtered","stepping_adaptive","stepping_adaptive_assist","stepping_microstep","stepping_microstep_assist","stepping_lift_probe","stepping_anatomical","stepping_anatomical_ankle","stepping_anatomical70","stepping_anatomical60"]
    var ik_profile:=controller_profile in ["stepping_ik","stepping_ik_load","stepping_spatial","stepping_spatial_load","stepping_stance","stepping_capture","stepping_capture_filtered","stepping_adaptive","stepping_adaptive_assist","stepping_microstep","stepping_microstep_assist","stepping_lift_probe","stepping_anatomical","stepping_anatomical_ankle","stepping_anatomical70","stepping_anatomical60"]
    var com:=Vector3.ZERO
    var com_v:=Vector3.ZERO
    var mass:=0.0
    for row in layout:
        var body: RigidBody3D=b[row.id]
        com+=body.position*float(row.mass)
        com_v+=body.linear_velocity*float(row.mass)
        mass+=float(row.mass)
    com/=mass
    com_v/=mass
    var capture:=flat(com)+flat(com_v)*sqrt(clampf(com.y,0.3,1.3)/9.81)
    var left:=flat(b.LFoot.position)
    var right:=flat(b.RFoot.position)
    var support:=Geometry3D.get_closest_point_to_segment(capture,left,right) if g_l and g_r else (left if g_l else right)
    if (g_l or g_r) and pelvis.position.y>=0.55:
        c.max_capture_error=maxf(c.max_capture_error,capture.distance_to(support))
    if pelvis.position.y<0.55:
        if c.swing!="":
            c.step_aborts+=1
            c.step_events.append([tick,c.swing,"fall"])
            c.swing=""
        return
    if c.swing!="":
        var swing: RigidBody3D=b[c.swing]
        var stance_grounded: bool=g_r if c.swing=="LFoot" else g_l
        if load_profile and c.swing_tick==0:
            var stance: ContactFoot=b.RFoot if c.swing=="LFoot" else b.LFoot
            var free_foot: ContactFoot=swing as ContactFoot
            var total:=stance.vertical_load_n+free_foot.vertical_load_n
            if total>=0.5*mass*9.81:
                c.max_stance_share=maxf(c.max_stance_share,stance.vertical_load_n/maxf(total,0.001))
            var ready:=stance.ready_sample and free_foot.ready_sample and stance.floor_contacts>0 and total>=0.5*mass*9.81 and stance.vertical_load_n>=transfer_ratio*total
            if controller_profile in ["stepping_stance","stepping_capture","stepping_capture_filtered","stepping_adaptive","stepping_adaptive_assist","stepping_microstep","stepping_microstep_assist","stepping_lift_probe","stepping_anatomical","stepping_anatomical_ankle","stepping_anatomical70","stepping_anatomical60"]:
                if total>=0.5*mass*9.81:
                    c.transfer_share_sum+=stance.vertical_load_n/maxf(total,0.001)
                    c.transfer_samples+=1
                var distance:=flat(capture-stance.position).length()
                var patch_distance:=foot_patch_distance(capture,stance)
                var contact_ok:=stance.ready_sample and free_foot.ready_sample and stance.floor_contacts>0
                var weight_ok:=total>=0.5*mass*9.81
                var share_ok:=total>0.0 and stance.vertical_load_n>=transfer_ratio*total
                # Capture margin outside projected capsule; conservative 8 cm.
                var capture_ok:=patch_distance<0.08 if controller_profile in ["stepping_capture","stepping_capture_filtered","stepping_adaptive","stepping_adaptive_assist","stepping_microstep","stepping_microstep_assist","stepping_lift_probe","stepping_anatomical","stepping_anatomical_ankle","stepping_anatomical70","stepping_anatomical60"] else distance<0.20
                ready=ready and capture_ok
                if controller_profile in ["stepping_capture_filtered","stepping_adaptive","stepping_adaptive_assist","stepping_microstep","stepping_microstep_assist","stepping_lift_probe","stepping_anatomical","stepping_anatomical_ankle","stepping_anatomical70","stepping_anatomical60"]:
                    # Low-pass only force samples. Stale/absent raw contact never earns a release.
                    if not contact_ok:
                        c.filtered_stance_n=0.0
                        c.filtered_total_n=0.0
                    else:
                        c.filtered_stance_n=lerpf(c.filtered_stance_n,stance.vertical_load_n,0.2)
                        c.filtered_total_n=lerpf(c.filtered_total_n,total,0.2)
                    weight_ok=c.filtered_total_n>=0.5*mass*9.81
                    share_ok=c.filtered_stance_n>=transfer_ratio*c.filtered_total_n
                    ready=contact_ok and stance.vertical_load_n>=load_threshold_n and weight_ok and share_ok and capture_ok
                var d: Dictionary=c.transfer_diagnostics
                d.samples+=1
                d.contact_ok+=int(contact_ok)
                d.weight_ok+=int(weight_ok)
                d.share_ok+=int(share_ok)
                d.capture_ok+=int(capture_ok)
                d.all_ok+=int(ready)
                d.min_capture_distance_m=minf(d.min_capture_distance_m,distance)
                d.max_capture_distance_m=maxf(d.max_capture_distance_m,distance)
                c.transfer_trace.append([tick,c.swing,stance.vertical_load_n,total,distance,patch_distance,contact_ok,weight_ok,share_ok,capture_ok,c.filtered_stance_n,c.filtered_total_n])
            c.transfer_ticks=c.transfer_ticks+1 if ready else 0
            c.transfer_diagnostics.max_ready_streak=maxi(c.transfer_diagnostics.max_ready_streak,c.transfer_ticks)
            if c.transfer_ticks>=6:
                c.swing_start=swing.position
                if controller_profile in ["stepping_capture","stepping_capture_filtered","stepping_adaptive","stepping_adaptive_assist","stepping_microstep","stepping_microstep_assist","stepping_lift_probe","stepping_anatomical","stepping_anatomical_ankle","stepping_anatomical70","stepping_anatomical60"]:
                    var wish: Vector3=flat(pelvis.position)+(flat(pelvis.position)+Vector3(0.18 if moving else 0.0,0,0)-flat(pelvis.position)).limit_length(0.24)
                    wish.z=stance.position.z+(-0.20 if c.swing=="LFoot" else 0.20)
                    wish.y=0.075
                    if flat(wish-pelvis.position).length()<0.35:
                        c.swing_target=wish
                if controller_profile in ["stepping_adaptive","stepping_adaptive_assist"]:
                    var revised:=adaptive_foot_target(pelvis.position,stance.position,capture,c.swing,moving)
                    if (revised.z-stance.position.z)*(-1.0 if c.swing=="LFoot" else 1.0)>=0.10:
                        c.swing_target=revised
                if controller_profile in ["stepping_microstep","stepping_microstep_assist","stepping_lift_probe","stepping_anatomical","stepping_anatomical_ankle","stepping_anatomical70","stepping_anatomical60"] and moving and c.last_landed!="":
                    # Small subsequent step relative to the measured swing foot, not stale pelvis motion.
                    var wish: Vector3=swing.position+Vector3(0.09,0,0)
                    wish.z=stance.position.z+(-0.20 if c.swing=="LFoot" else 0.20)
                    wish=swing.position+flat(wish-swing.position).limit_length(0.14)
                    wish.y=0.075
                    if (wish.z-stance.position.z)*(-1.0 if c.swing=="LFoot" else 1.0)>=0.10:
                        c.swing_target=wish
                c.swing_tick=tick
                c.airborne_ticks=0
                c.airborne_streak=0
                c.max_airborne_streak=0
                c.max_air_clearance_m=0.0
                c.shift_until=tick
                c.load_releases+=1
                c.step_events.append([tick,c.swing,"load_ready"])
            elif tick>=c.shift_until:
                c.step_aborts+=1
                c.step_events.append([tick,c.swing,"load_timeout"])
                c.swing=""
                c.cooldown=tick+18
            return
        if shift_profile and tick<c.shift_until:
            if not stance_grounded:
                c.step_aborts+=1
                c.step_events.append([tick,c.swing,"shift_contact_lost"])
                c.swing=""
                c.cooldown=tick+18
            return
        if shift_profile and tick==c.shift_until:
            c.swing_start=swing.position
            c.swing_tick=tick
        var t:=clampf(float(tick-c.swing_tick)/(STEP_DURATION*120.0),0.0,1.0)
        if not stance_grounded:
            c.lost_contact+=1
            if not shift_profile or c.lost_contact>=6:
                c.step_aborts+=1
                c.step_events.append([tick,c.swing,"stance_contact_lost"])
                c.swing=""
                c.cooldown=tick+18
            return
        c.lost_contact=0
        if swing is ContactFoot and swing.ready_sample and swing.floor_contacts==0:
            c.airborne_ticks+=1
            c.airborne_streak+=1
            c.max_airborne_streak=maxi(c.max_airborne_streak,c.airborne_streak)
            var clearance: float=swing.position.y-0.07-0.08*absf(swing.basis.y.y)
            c.max_air_clearance_m=maxf(c.max_air_clearance_m,clearance)
        else:
            c.airborne_streak=0
        if t>=1.0 and controller_profile in ["stepping_stance","stepping_capture","stepping_capture_filtered","stepping_adaptive","stepping_adaptive_assist","stepping_microstep","stepping_microstep_assist","stepping_lift_probe","stepping_anatomical","stepping_anatomical_ankle","stepping_anatomical70","stepping_anatomical60"]:
            if c.landing_ticks==0: c.landing_attempts+=1
            c.landing_ticks+=1
            var contact_ok:=landing_grounded(swing)
            var horizontal_error:=flat(swing.position).distance_to(flat(c.swing_target))
            var position_ok:=horizontal_error<0.13
            var velocity_ok:=absf(swing.linear_velocity.y)<0.35
            var confirmed:=contact_ok and position_ok and velocity_ok
            c.landing_contact_ticks=c.get("landing_contact_ticks",0)+1 if confirmed else 0
            var d: Dictionary=c.landing_diagnostics
            d.samples+=1
            d.contact_ok+=int(contact_ok)
            d.position_ok+=int(position_ok)
            d.velocity_ok+=int(velocity_ok)
            d.all_ok+=int(confirmed)
            d.max_ready_streak=maxi(d.max_ready_streak,c.landing_contact_ticks)
            d.max_horizontal_error_m=maxf(d.max_horizontal_error_m,horizontal_error)
            c.landing_trace.append([tick,c.swing,contact_ok,horizontal_error,absf(swing.linear_velocity.y),confirmed,swing.position.y])
            if c.landing_contact_ticks>=4:
                c.step_landings+=1
                var travel:=flat(swing.position-c.swing_start).length()
                c.landing_motion.append([tick,c.swing,c.airborne_ticks,travel,c.max_airborne_streak,c.max_air_clearance_m])
                if c.airborne_ticks>=2 and travel>=0.05: c.airborne_landings+=1
                c.last_landed=c.swing
                c.step_events.append([tick,c.swing,"landed"])
            elif c.landing_ticks>=(36 if controller_profile in ["stepping_adaptive","stepping_adaptive_assist"] else 24):
                c.step_aborts+=1
                c.step_events.append([tick,c.swing,"landing_timeout"])
            else:
                c.ik_goal=c.swing_target
                c.ik_goal_valid=true
                return
            c.swing=""
            c.cooldown=tick+(24 if controller_profile in ["stepping_adaptive","stepping_adaptive_assist"] and confirmed else 12)
            return
        if t>=1.0:
            if landing_grounded(swing) and flat(swing.position).distance_to(flat(c.swing_target))<0.13:
                c.step_landings+=1
                c.last_landed=c.swing
                c.step_events.append([tick,c.swing,"landed"])
            else:
                c.step_aborts+=1
                c.step_events.append([tick,c.swing,"landing_missed"])
            c.swing=""
            c.cooldown=tick+12
            return
        if controller_profile in ["stepping_adaptive","stepping_adaptive_assist"] and t<0.65:
            var stance: RigidBody3D=b.RFoot if c.swing=="LFoot" else b.LFoot
            var revised:=adaptive_foot_target(pelvis.position,stance.position,capture,c.swing,moving)
            var correction: Vector3=flat(revised-c.swing_target).limit_length(0.003)
            if (c.swing_target.z+correction.z-stance.position.z)*(-1.0 if c.swing=="LFoot" else 1.0)>=0.10:
                c.swing_target+=correction
                c.retarget_ticks+=1
                c.max_retarget_delta_m=maxf(c.max_retarget_delta_m,correction.length())
        var smooth_t:=t*t*(3.0-2.0*t)
        var goal: Vector3=c.swing_start.lerp(c.swing_target,smooth_t)
        goal.y+=(0.08 if controller_profile in ["stepping_adaptive","stepping_adaptive_assist"] else 0.12)*sin(PI*t)
        if ik_profile:
            c.ik_goal=goal
            c.ik_goal_valid=true
            return
        var assist: Vector3=(goal-swing.position)*750.0-swing.linear_velocity*18.0
        assist=assist.limit_length(180.0)
        # Paired internal force: approximate muscle action between foot and pelvis.
        swing.apply_central_force(assist)
        pelvis.apply_central_force(-assist)
        return
    if tick<c.cooldown or not (g_l and g_r):
        return
    var error:=capture-support
    var direction:=Vector3(1,0,0) if moving else error.normalized()
    if not moving and error.length()<step_trigger: return
    if moving and abs(com_v.x)<0.05 and error.length()<0.06: return
    var side: String="LFoot" if left.dot(direction)<right.dot(direction) else "RFoot"
    if moving and c.last_landed!="":
        side="RFoot" if c.last_landed=="LFoot" else "LFoot"
    var foot: RigidBody3D=b[side]
    var stance: RigidBody3D=b.RFoot if side=="LFoot" else b.LFoot
    var wish:=capture+(Vector3(0.20,0,0) if moving else direction*0.07)
    # Limit stride relative to hip and preserve lateral foot separation (fixed forward heading).
    wish=flat(pelvis.position)+(wish-flat(pelvis.position)).limit_length(0.35)
    wish.z=minf(wish.z,stance.position.z-0.18) if side=="LFoot" else maxf(wish.z,stance.position.z+0.18)
    wish.y=0.075
    if flat(wish-pelvis.position).length()>0.38: return
    if flat(wish-foot.position).length()<0.09: return
    c.swing=side
    c.swing_start=foot.position
    c.swing_target=wish
    c.swing_tick=0 if load_profile else tick
    c.transfer_ticks=0
    c.filtered_stance_n=0.0
    c.filtered_total_n=0.0
    c.landing_ticks=0
    c.landing_contact_ticks=0
    c.shift_until=tick+(108 if controller_profile in ["stepping_capture","stepping_capture_filtered","stepping_adaptive","stepping_adaptive_assist","stepping_microstep","stepping_microstep_assist","stepping_lift_probe","stepping_anatomical","stepping_anatomical_ankle","stepping_anatomical70","stepping_anatomical60"] else 72) if load_profile else (tick+22 if shift_profile else tick)
    c.lost_contact=0
    c.step_starts+=1
    c.step_events.append([tick,side,"started"])

# Same two-link sagittal target geometry as WPLegIK.h, in meters.
func solve_leg_ik(x: float, down: float, upper: float, lower: float) -> Vector2:
    var min_flex:=deg_to_rad(5.0)
    var max_flex:=deg_to_rad(65.0 if controller_profile=="stepping_anatomical70" else (55.0 if controller_profile=="stepping_anatomical60" else 85.0))
    var min_reach:=sqrt(upper*upper+lower*lower+2.0*upper*lower*cos(max_flex))
    var max_reach:=sqrt(upper*upper+lower*lower+2.0*upper*lower*cos(min_flex))
    var length:=Vector2(x,down).length()
    var d:=clampf(length,min_reach,max_reach)
    var flex:=acos(clampf((d*d-upper*upper-lower*lower)/(2.0*upper*lower),-1.0,1.0))
    var offset:=atan2(lower*sin(flex),upper+lower*cos(flex))
    var heading:=atan2(x,down) if length>0.00000001 else 0.0
    return Vector2(clampf(heading+offset,-PI/4,PI/4),flex)

func motors(c: Dictionary):
    var bodies: Dictionary=c.bodies
    var rests: Dictionary=c.rests
    var moving: bool=c.mode==2 and tick>=120
    var wave: float=sin(tick/120.0*7.0) if moving and controller_profile not in ["stepping","stepping_shift","stepping_load","stepping_ik","stepping_ik_load","stepping_spatial","stepping_spatial_load","stepping_stance","stepping_capture","stepping_capture_filtered","stepping_adaptive","stepping_adaptive_assist","stepping_microstep","stepping_microstep_assist","stepping_lift_probe","stepping_anatomical","stepping_anatomical_ankle","stepping_anatomical70","stepping_anatomical60"] else 0.0
    var target: Dictionary=rests.duplicate()
    for key in ["LThigh","RThigh","LShin","RShin"]:
        var sign_value: float=1.0 if key.begins_with("L") else -1.0
        var angle: float=deg_to_rad(22.0*wave*sign_value)
        if key.ends_with("Shin"): angle-=deg_to_rad(8.0+25.0*maxf(0.0,-wave*sign_value))
        target[key]=Quaternion(Vector3(0,0,1),angle)*rests[key]
    var g_l:=grounded(bodies.LFoot)
    var g_r:=grounded(bodies.RFoot)
    c.ik_goal_valid=false
    if controller_profile in ["stepping","stepping_shift","stepping_load","stepping_ik","stepping_ik_load","stepping_spatial","stepping_spatial_load","stepping_stance","stepping_capture","stepping_capture_filtered","stepping_adaptive","stepping_adaptive_assist","stepping_microstep","stepping_microstep_assist","stepping_lift_probe","stepping_anatomical","stepping_anatomical_ankle","stepping_anatomical70","stepping_anatomical60"]:
        plan_step(c,moving,g_l,g_r)
    if controller_profile=="ik_gait" and moving and (g_l or g_r):
        var alpha:=gait_speed/1.8 if moving else 0.0
        for side in ["L","R"]:
            var phase:=tick/120.0*7.0+(PI if side=="R" else 0.0)
            var sw:=sin(phase)
            var ik:=solve_leg_ik(0.18*alpha*sw,0.76-0.10*alpha*maxf(0.0,sw),0.39,0.38)
            var blend:=clampf(alpha*3.0,0.0,1.0)
            target[side+"Thigh"]=target[side+"Thigh"].slerp(Quaternion(Vector3(0,0,1),ik.x)*rests[side+"Thigh"],blend)
            target[side+"Shin"]=target[side+"Shin"].slerp(Quaternion(Vector3(0,0,1),ik.x-ik.y)*rests[side+"Shin"],blend)
            target[side+"Foot"]=rests[side+"Foot"]
    if c.ik_goal_valid and c.swing!="":
        # Convert the world foot-center goal into a pelvis-relative sagittal ankle goal.
        # The foot is not moved directly: only the existing equal/opposite PD torques act.
        var pelvis_body: RigidBody3D=bodies.Pelvis
        var frame: Basis=pelvis_body.basis*Basis(rests.Pelvis).inverse()
        var side: String=c.swing.left(1)
        var hip:=pelvis_body.position+frame*Vector3(0,-0.02,-0.12 if side=="L" else 0.12)
        var ankle_goal: Vector3=c.ik_goal+Vector3(-0.07,0.06,0)
        var delta:=frame.inverse()*(ankle_goal-hip)
        var spatial:=controller_profile in ["stepping_spatial","stepping_spatial_load","stepping_stance","stepping_capture","stepping_capture_filtered","stepping_adaptive","stepping_adaptive_assist","stepping_microstep","stepping_microstep_assist","stepping_lift_probe","stepping_anatomical","stepping_anatomical_ankle","stepping_anatomical70","stepping_anatomical60"]
        var roll:=clampf(atan2(delta.z,-delta.y),-deg_to_rad(25.0),deg_to_rad(25.0)) if spatial else 0.0
        var down: float=-delta.y*cos(roll)+delta.z*sin(roll)
        var ik:=solve_leg_ik(delta.x,down,0.39,0.38)
        var plane:=Quaternion(Vector3(1,0,0),-roll)
        target[side+"Thigh"]=plane*Quaternion(Vector3(0,0,1),ik.x)*rests[side+"Thigh"]
        target[side+"Shin"]=plane*Quaternion(Vector3(0,0,1),ik.x-ik.y)*rests[side+"Shin"]
        var predicted_side: float=(0.39*cos(ik.x)+0.38*cos(ik.x-ik.y))*sin(roll)
        c.ik_max_lateral_residual=maxf(c.ik_max_lateral_residual,absf(delta.z-predicted_side))
        # Compensate pelvis pitch: desired foot axis is horizontal in world.
        target[side+"Foot"]=frame.get_rotation_quaternion().inverse()*rests[side+"Foot"]
        c.ik_samples+=1
        c.ik_error_sum+=bodies[c.swing].position.distance_to(c.ik_goal)
        if controller_profile=="stepping_adaptive_assist" or (controller_profile=="stepping_microstep_assist" and c.last_landed!=""):
            var swing_body: RigidBody3D=bodies[c.swing]
            var assist: Vector3=((c.ik_goal-swing_body.position)*350.0-(swing_body.linear_velocity-pelvis_body.linear_velocity)*12.0).limit_length(90.0)
            swing_body.apply_central_force(assist)
            pelvis_body.apply_central_force(-assist)
            c.swing_assist_ticks+=1
        if controller_profile=="stepping_lift_probe" and tick-c.swing_tick<int(0.65*STEP_DURATION*120.0):
            var stance: ContactFoot=bodies.RFoot if c.swing=="LFoot" else bodies.LFoot
            var swing_body: RigidBody3D=bodies[c.swing]
            if stance.ready_sample and stance.floor_contacts>0 and stance.vertical_load_n>=load_threshold_n:
                var lift:=clampf((c.ik_goal.y-swing_body.position.y)*1800.0-(swing_body.linear_velocity.y-pelvis_body.linear_velocity.y)*45.0,0.0,180.0)
                swing_body.apply_central_force(Vector3(0,lift,0))
                pelvis_body.apply_central_force(Vector3(0,-lift,0))
                c.lift_ticks+=int(lift>0)
                c.max_lift_force_n=maxf(c.max_lift_force_n,lift)
        c.ik_max_lateral_error=maxf(c.ik_max_lateral_error,absf(delta.z))
    if controller_profile in ["stepping_stance","stepping_capture","stepping_capture_filtered","stepping_adaptive","stepping_adaptive_assist","stepping_microstep","stepping_microstep_assist","stepping_lift_probe","stepping_anatomical","stepping_anatomical_ankle","stepping_anatomical70","stepping_anatomical60"] and c.swing!="" and c.swing_tick>0 and bodies.Pelvis.position.y>0.55:
        var pelvis_body: RigidBody3D=bodies.Pelvis
        var frame: Basis=pelvis_body.basis*Basis(rests.Pelvis).inverse()
        for side in ["L","R"]:
            if not (g_l if side=="L" else g_r): continue
            if c.swing==side+"Foot" and c.swing_tick>0: continue
            var foot: RigidBody3D=bodies[side+"Foot"]
            var hip:=pelvis_body.position+frame*Vector3(0,-0.02,-0.12 if side=="L" else 0.12)
            var delta:=frame.inverse()*(foot.position+Vector3(-0.07,0.06,0)-hip)
            var roll:=clampf(atan2(delta.z,-delta.y),-deg_to_rad(25.0),deg_to_rad(25.0))
            var down: float=-delta.y*cos(roll)+delta.z*sin(roll)
            # Modest extension target; bounded by the existing knee geometry and motors.
            var ik:=solve_leg_ik(delta.x,down+0.015,0.39,0.38)
            var plane:=Quaternion(Vector3(1,0,0),-roll)
            target[side+"Thigh"]=target[side+"Thigh"].slerp(plane*Quaternion(Vector3(0,0,1),ik.x)*rests[side+"Thigh"],0.15)
            target[side+"Shin"]=target[side+"Shin"].slerp(plane*Quaternion(Vector3(0,0,1),ik.x-ik.y)*rests[side+"Shin"],0.15)
            target[side+"Foot"]=target[side+"Foot"].slerp(frame.get_rotation_quaternion().inverse()*rests[side+"Foot"],0.15)
            c.stance_ik_ticks+=1
        if c.swing!="" and c.swing_tick>0 and tick-c.swing_tick>=int(0.65*STEP_DURATION*120.0):
            var swing: RigidBody3D=bodies[c.swing]
            # Dissipative relative vertical velocity coupling, only while approaching landing.
            var relative_y: float=swing.linear_velocity.y-pelvis_body.linear_velocity.y
            var damping:=clampf(-relative_y*45.0,0.0,90.0)
            if damping>0.0 and swing.linear_velocity.y<0.0:
                swing.apply_central_force(Vector3(0,damping,0))
                pelvis_body.apply_central_force(Vector3(0,-damping,0))
                c.landing_damped_ticks+=1
    var gain_scale:=1.0 if g_l or g_r else 0.35
    for row in layout:
        if row.parent=="INDEX_NONE": continue
        var pa: RigidBody3D=bodies[row.parent]
        var ch: RigidBody3D=bodies[row.id]
        var want: Quaternion=pa.basis.get_rotation_quaternion()*target[row.parent].inverse()*target[row.id]
        if controller_profile=="stepping_anatomical_ankle" and c.ik_goal_valid and row.id==c.swing:
            # Fixed heading test: track level foot directly, rather than compensate only pelvis rotation.
            want=rests[row.id]
        var err:=error_rotation(want,ch.basis.get_rotation_quaternion())
        var kp:=18.0*motor_multiplier
        var kd:=sqrt(motor_multiplier)
        var limit:=18.0*motor_multiplier
        if controller_profile in ["posture","anchored","stepping","stepping_shift","stepping_load","ik_gait","stepping_ik","stepping_ik_load","stepping_spatial","stepping_spatial_load","stepping_stance","stepping_capture","stepping_capture_filtered","stepping_adaptive","stepping_adaptive_assist","stepping_microstep","stepping_microstep_assist","stepping_lift_probe","stepping_anatomical","stepping_anatomical_ankle","stepping_anatomical70","stepping_anatomical60"]:
            if row.id in ["SpineLower","SpineMid","Chest"]:
                kp=45.0*motor_multiplier; kd=9.0; limit=45.0*motor_multiplier
            elif row.id in ["LThigh","RThigh","LShin","RShin","LFoot","RFoot"]:
                kp=40.0*motor_multiplier; kd=7.0; limit=45.0*motor_multiplier
            else:
                kp=22.0; kd=4.0; limit=18.0
        if controller_profile in ["stepping","stepping_shift","stepping_load"] and c.swing!="" and tick>=c.shift_until and row.id.begins_with(c.swing.left(1)) and row.id in ["LThigh","RThigh","LShin","RShin","LFoot","RFoot"]:
            kp*=0.35
            kd*=0.65
        var tor: Vector3=(kp*err-kd*(ch.angular_velocity-pa.angular_velocity))*row.gain*gain_scale
        if row.id in HINGES:
            var hinge: Vector3=pa.basis*Vector3(0,0,1)
            tor=hinge*tor.dot(hinge)
        tor=tor.limit_length(limit*row.gain)
        ch.apply_torque(tor)
        pa.apply_torque(-tor)
    var pelvis: RigidBody3D=bodies.Pelvis
    if not (g_l or g_r) or pelvis.position.y<0.48: return
    if controller_profile in ["posture","anchored","stepping","stepping_shift","stepping_load","ik_gait","stepping_ik","stepping_ik_load","stepping_spatial","stepping_spatial_load","stepping_stance","stepping_capture","stepping_capture_filtered","stepping_adaptive","stepping_adaptive_assist","stepping_microstep","stepping_microstep_assist","stepping_lift_probe","stepping_anatomical","stepping_anatomical_ankle","stepping_anatomical70","stepping_anatomical60"]:
        # Explicit external upright assistance, active only on contact.
        var chest: RigidBody3D=bodies.Chest
        pelvis.apply_torque((70.0*error_rotation(rests.Pelvis,pelvis.basis.get_rotation_quaternion())-10.0*pelvis.angular_velocity).limit_length(65.0))
        chest.apply_torque((100.0*error_rotation(rests.Chest,chest.basis.get_rotation_quaternion())-12.0*chest.angular_velocity).limit_length(75.0))
    else:
        pelvis.apply_torque((18.0*motor_multiplier*error_rotation(rests.Pelvis,pelvis.basis.get_rotation_quaternion())-sqrt(motor_multiplier)*pelvis.angular_velocity).limit_length(18.0*motor_multiplier))
    var com:=Vector3.ZERO
    var mass:=0.0
    for row in layout:
        com+=bodies[row.id].position*float(row.mass)
        mass+=float(row.mass)
    com/=mass
    var support: Vector3=bodies.LFoot.position if g_l else bodies.RFoot.position
    if g_l and g_r:
        support=Geometry3D.get_closest_point_to_segment(Vector3(com.x,support.y,com.z),bodies.LFoot.position,bodies.RFoot.position)
    if controller_profile in ["stepping_shift","stepping_load","stepping_ik","stepping_ik_load","stepping_spatial","stepping_spatial_load","stepping_stance","stepping_capture","stepping_capture_filtered","stepping_adaptive","stepping_adaptive_assist","stepping_microstep","stepping_microstep_assist","stepping_lift_probe","stepping_anatomical","stepping_anatomical_ankle","stepping_anatomical70","stepping_anatomical60"] and c.swing!="":
        support=bodies.RFoot.position if c.swing=="LFoot" else bodies.LFoot.position
    var offset:=support-com
    offset.y=0
    var velocity:=pelvis.linear_velocity
    velocity.y=0
    var desired:=Vector3(gait_speed,0,0) if moving else Vector3.ZERO
    if controller_profile in ["stepping_shift","stepping_load","stepping_ik","stepping_ik_load","stepping_spatial","stepping_spatial_load","stepping_stance","stepping_capture","stepping_capture_filtered","stepping_adaptive","stepping_adaptive_assist","stepping_microstep","stepping_microstep_assist","stepping_lift_probe","stepping_anatomical","stepping_anatomical_ankle","stepping_anatomical70","stepping_anatomical60"]:
        desired*=clampf((tick-120)/90.0,0.0,1.0) if moving else 0.0
        if c.swing!="" and tick<c.shift_until:
            desired=Vector3.ZERO
    var force: Vector3=(desired-velocity)*650.0+offset.limit_length(.35)*(650.0 if moving else 1800.0)
    if controller_profile in ["stepping_shift","stepping_load","stepping_ik","stepping_ik_load","stepping_spatial","stepping_spatial_load","stepping_stance","stepping_capture","stepping_capture_filtered","stepping_adaptive","stepping_adaptive_assist","stepping_microstep","stepping_microstep_assist","stepping_lift_probe","stepping_anatomical","stepping_anatomical_ankle","stepping_anatomical70","stepping_anatomical60"] and c.swing!="":
        force=(desired-velocity)*400.0+offset.limit_length(0.35)*1700.0
    if controller_profile=="anchored" and not moving:
        var anchor_error: Vector3=c.origin-pelvis.position
        anchor_error.y=0.0
        # Experimental world-space station keeping; external assistance, not foot traction.
        force += anchor_error.limit_length(0.35)*anchor_gain
    if controller_profile in ["stepping_stance","stepping_capture","stepping_capture_filtered","stepping_adaptive","stepping_adaptive_assist","stepping_microstep","stepping_microstep_assist","stepping_lift_probe","stepping_anatomical","stepping_anatomical_ankle","stepping_anatomical70","stepping_anatomical60"] and c.swing!="" and c.swing_tick>0:
        # Explicit external balance assist remains, now damped using whole-body COM velocity.
        var com_velocity:=Vector3.ZERO
        for row in layout:
            com_velocity+=bodies[row.id].linear_velocity*float(row.mass)
        com_velocity/=mass
        com_velocity.y=0.0
        force=offset.limit_length(0.25)*1400.0+(desired*0.55-com_velocity)*650.0
    if controller_profile in ["stepping_capture","stepping_capture_filtered","stepping_adaptive","stepping_adaptive_assist","stepping_microstep","stepping_microstep_assist","stepping_lift_probe","stepping_anatomical","stepping_anatomical_ankle","stepping_anatomical70","stepping_anatomical60"] and c.swing!="" and c.swing_tick==0:
        var com_velocity:=Vector3.ZERO
        for row in layout:
            com_velocity+=bodies[row.id].linear_velocity*float(row.mass)
        com_velocity/=mass
        com_velocity.y=0.0
        # Track the target stance foot and brake whole-body momentum before swing release.
        force=offset.limit_length(0.25)*2100.0-com_velocity*850.0
    pelvis.apply_central_force(force.limit_length(650.0))

func step():
    tick+=1
    var current_contacts: Array=[]
    for c in cases:
        current_contacts.append(sample_contacts(c))
        if c.mode==0 and tick==36: c.bodies.Chest.apply_central_impulse(Vector3(65,18,0))
        if disturbance>0.0 and c.mode==1 and tick==240: c.bodies.Chest.apply_central_impulse(Vector3(disturbance,0,0))
        if c.mode!=0: motors(c)
        var pelvis: RigidBody3D=c.bodies.Pelvis
        c.min_pelvis=minf(c.min_pelvis,pelvis.position.y)
        c.final_pelvis=pelvis.position.y
        var chest_up: float=c.bodies.Chest.basis.y.y
        c.min_chest_up=minf(c.min_chest_up,chest_up)
        c.final_chest_up=chest_up
        c.displacement=(Vector2(pelvis.position.x,pelvis.position.z)-Vector2(c.origin.x,c.origin.z)).length()
        c.max_displacement=maxf(c.max_displacement,c.displacement)
        for a in c.anchors:
            var gap: float=a[0].to_global(a[2]).distance_to(a[1].to_global(a[3]))
            c.max_gap=maxf(c.max_gap,gap)
        for body in c.bodies.values():
            if not body.position.is_finite() or not body.linear_velocity.is_finite(): c.finite=false
        for side in ["L","R"]:
            var thigh: RigidBody3D=c.bodies[side+"Thigh"]
            var shin: RigidBody3D=c.bodies[side+"Shin"]
            var down_in_thigh: Vector3=thigh.basis.inverse()*(-shin.basis.y)
            var flex_deg:=rad_to_deg(atan2(-down_in_thigh.x,-down_in_thigh.y))
            c.knee_stats.min_deg=minf(c.knee_stats.min_deg,flex_deg)
            c.knee_stats.max_deg=maxf(c.knee_stats.max_deg,flex_deg)
            if c.ik_goal_valid and c.swing==side+"Foot":
                c.knee_stats.swing_max_deg=maxf(c.knee_stats.swing_max_deg,flex_deg)
                c.knee_stats.swing_samples+=1
    if tick%4==0:
        var sample: Array=[]
        var goals: Array=[]
        for c in cases:
            var sample_bodies: Array=[]
            for row in layout:
                var b: RigidBody3D=c.bodies[row.id]
                var pos: Vector3=b.position-c.origin
                var axis: Vector3=b.basis.y
                sample_bodies.append([[pos.x,pos.z,pos.y],[axis.x,axis.z,axis.y]])
            sample.append(sample_bodies)
            if c.ik_goal_valid:
                var goal: Vector3=c.ik_goal-c.origin
                goals.append([c.swing,[goal.x,goal.z,goal.y]])
            else:
                goals.append(null)
        ik_frames.append(goals)
        frames.append(sample)
        contact_frames.append(current_contacts)
    if tick>=steps:
        var summary: Array=[]
        for c in cases:
            summary.append({"mode":c.mode,"max_joint_gap_m":c.max_gap,"finite":c.finite,"max_chest_tilt_deg":rad_to_deg(acos(clampf(c.min_chest_up,-1.0,1.0))),"final_chest_tilt_deg":rad_to_deg(acos(clampf(c.final_chest_up,-1.0,1.0))),"min_pelvis_m":c.min_pelvis,"final_pelvis_m":c.final_pelvis,"displacement_m":c.displacement,"max_displacement_m":c.max_displacement,"step_starts":c.step_starts,"step_landings":c.step_landings,"step_aborts":c.step_aborts,"max_capture_error_m":c.max_capture_error,"step_events":c.step_events,"ik_samples":c.ik_samples,"ik_mean_tracking_error_m":c.ik_error_sum/maxi(c.ik_samples,1),"ik_max_lateral_error_m":c.ik_max_lateral_error,"ik_max_lateral_residual_m":c.ik_max_lateral_residual,"max_stance_share":c.max_stance_share,"load_releases":c.load_releases,"stance_ik_ticks":c.stance_ik_ticks,"landing_attempts":c.landing_attempts,"landing_damped_ticks":c.landing_damped_ticks,"mean_transfer_share":c.transfer_share_sum/maxi(c.transfer_samples,1),"transfer_diagnostics":c.transfer_diagnostics,"transfer_trace":c.transfer_trace,"landing_diagnostics":c.landing_diagnostics,"landing_trace":c.landing_trace,"retarget_ticks":c.retarget_ticks,"max_retarget_delta_m":c.max_retarget_delta_m,"swing_assist_ticks":c.swing_assist_ticks,"airborne_landings":c.airborne_landings,"knee_stats":c.knee_stats,"lift_ticks":c.lift_ticks,"max_lift_force_n":c.max_lift_force_n,"landing_motion":c.landing_motion,"contact_stats":c.contact_stats})
        var out:=FileAccess.open("res://probe_result.json",FileAccess.WRITE)
        out.store_string(JSON.stringify({"engine":Engine.get_version_info().string,"fps":120,"seconds":steps/120.0,"motor_multiplier":motor_multiplier,"controller_profile":controller_profile,"anchor_gain":anchor_gain,"disturbance_ns":disturbance,"gait_speed_m_s":gait_speed,"step_trigger_m":step_trigger,"contact_mode":contact_mode,"load_threshold_n":load_threshold_n,"transfer_ratio":transfer_ratio,"summary":summary,"frames":frames,"contact_frames":contact_frames,"ik_frames":ik_frames}))
        out.close()
        print(JSON.stringify(summary))
        quit()
