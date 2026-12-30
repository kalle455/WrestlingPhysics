// EXPERIMENTAL: runtime assembly and gains require local Chaos testing.
#include "WPPhysicsFighter.h"
#include "WPLegIK.h"
#include "WPStanceControl.h"
#include "WPKneeCalibration.h"
#include "WPPhysicsRigBridge.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/SceneComponent.h"
#include "PhysicsEngine/PhysicsConstraintComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

const AWPPhysicsFighter::FPartDesc AWPPhysicsFighter::Specs[Count] = {
    {TEXT("Pelvis"),      {0,0,94},   {0,0,90}, 11,20,14, INDEX_NONE, {0,0,94}, 0,0,0, 1.0f},
    {TEXT("SpineLower"),  {0,0,108},  {0,0,0},  10,11,7,  Pelvis, {0,0,103}, 18,18,18, .8f},
    {TEXT("SpineMid"),    {0,0,122},  {0,0,0},  11,12,6,  SpineLower, {0,0,115}, 16,16,16, .8f},
    {TEXT("Chest"),       {0,0,137},  {0,0,0},  14,15,9,  SpineMid, {0,0,129}, 22,22,25, 1.0f},
    {TEXT("Neck"),        {0,0,153},  {0,0,0},   5,8,1.5f, Chest, {0,0,147}, 25,25,30, .35f},
    {TEXT("Head"),        {0,0,165},  {0,0,0},  10,12,5, Neck, {0,0,158}, 30,30,35, .55f},
    {TEXT("Clavicle_L"),  {0,-19,141},{0,0,90},  5,11,1, Chest, {0,-8,141}, 18,25,20, .45f},
    {TEXT("Arm_L"),       {0,-30,125},{0,0,0},   7,17,4, LClavicle, {0,-27,141}, 80,80,65, 1.0f},
    {TEXT("Forearm_L"),   {0,-35,96}, {0,0,0},   6,16,3, LUpperArm, {0,-33,110}, 30,70,30, .8f},
    {TEXT("Hand_L"),      {0,-36,74}, {0,0,0},  5,9,1, LForearm, {0,-36,82}, 35,40,30, .35f},
    {TEXT("Clavicle_R"),  {0,19,141}, {0,0,90},  5,11,1, Chest, {0,8,141}, 18,25,20, .45f},
    {TEXT("Arm_R"),       {0,30,125}, {0,0,0},   7,17,4, RClavicle, {0,27,141}, 80,80,65, 1.0f},
    {TEXT("Forearm_R"),   {0,35,96},  {0,0,0},   6,16,3, RUpperArm, {0,33,110}, 30,70,30, .8f},
    {TEXT("Hand_R"),      {0,36,74},  {0,0,0},   5,9,1, RForearm, {0,36,82}, 35,40,30, .35f},
    {TEXT("Thigh_L"),     {0,-12,73}, {0,0,0},   9,21,10, Pelvis, {0,-12,92}, 55,55,35, 1.0f},
    {TEXT("Shin_L"),      {0,-12,34}, {0,0,0},   7,20,6, LThigh, {0,-12,53}, 20,65,20, 1.0f},
    {TEXT("Foot_L"),      {7,-12,9},  {90,0,0},  7,15,2, LShin, {0,-12,15}, 35,35,20, .65f},
    {TEXT("Thigh_R"),     {0,12,73},  {0,0,0},   9,21,10, Pelvis, {0,12,92}, 55,55,35, 1.0f},
    {TEXT("Shin_R"),      {0,12,34},  {0,0,0},   7,20,6, RThigh, {0,12,53}, 20,65,20, 1.0f},
    {TEXT("Foot_R"),      {7,12,9},   {90,0,0},  7,15,2, RShin, {0,12,15}, 35,35,20, .65f}
};

namespace {
FVector ClampMagnitude(const FVector& V, float Max)
{
    return V.GetClampedToMaxSize(FMath::Max(0.f, Max));
}
// Shortest rotation error, expressed in world-space radians.
FVector RotationError(FQuat Desired, FQuat Actual)
{
    FQuat Q = Desired * Actual.Inverse();
    Q.Normalize();
    if (Q.W < 0.f) Q = FQuat(-Q.X,-Q.Y,-Q.Z,-Q.W);
    FVector Axis; double Angle;
    Q.ToAxisAndAngle(Axis, Angle);
    return FMath::IsNearlyZero(Angle) ? FVector::ZeroVector : Axis * Angle;
}
}

AWPPhysicsFighter::AWPPhysicsFighter()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickGroup = TG_PrePhysics;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(RootComponent);
    PoseMesh = CreateDefaultSubobject<UPoseableMeshComponent>(TEXT("HumanoidPose"));
    PoseMesh->SetupAttachment(RootComponent);
    PoseMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    PoseMesh->SetVisibility(false);
    RigBridge = CreateDefaultSubobject<UWPPhysicsRigBridge>(TEXT("RigBridge"));
}
void AWPPhysicsFighter::BeginPlay()
{
    Super::BeginPlay();
    SpawnOrigin = GetActorLocation();
    FacingYaw = GetActorRotation().Yaw;
    bStrideMode = FParse::Param(FCommandLine::Get(), TEXT("WPStride"));
    BuildBody();
    BuildJoints();
    if (bStrideMode) ClearStride();
    SetupHumanoidRig();
    UpdateCamera();
}
void AWPPhysicsFighter::BuildBody()
{
    for (int32 I=0; I<Count; ++I)
    {
        const auto& S = Specs[I];
        auto* B = NewObject<UCapsuleComponent>(this, S.Name);
        AddInstanceComponent(B);
        B->SetCapsuleSize(S.Radius, S.HalfHeight);
        B->SetMobility(EComponentMobility::Movable);
        B->SetCollisionProfileName(TEXT("PhysicsActor"));
        B->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        B->SetLinearDamping(0.35f);
        B->SetAngularDamping(1.0f);
        B->RegisterComponent();
        B->SetWorldLocationAndRotation(GetActorTransform().TransformPosition(S.Center),
            GetActorQuat() * S.Rotation.Quaternion());
        B->SetSimulatePhysics(true);
        if (bStrideMode && (I==LFoot || I==RFoot)) B->SetNotifyRigidBodyCollision(true);
        B->SetMassOverrideInKg(NAME_None, S.Mass, true);
        Bodies.Add(B);
    }
}
void AWPPhysicsFighter::SetupHumanoidRig()
{
    // The sandbox still works without imported UE assets.
    if (!HumanoidMesh)
        HumanoidMesh = LoadObject<USkeletalMesh>(nullptr,
            TEXT("/Game/WrestlingPhysics/Rig/WP_Humanoid.WP_Humanoid"));
    if (!HumanoidMesh)
    {
        UE_LOG(LogTemp, Display, TEXT("Humanoid mesh not imported; using physics debug capsules."));
        return;
    }

    TArray<FWPRigBinding> Bindings;
    auto Add = [&](int32 Index, const TCHAR* Name, const TCHAR* From, const TCHAR* To,
        FVector Proximal, FVector Distal)
    {
        const auto& S = Specs[Index];
        Bindings.Add({FName(Name), FName(From), FName(To), Bodies[Index].Get(),
            S.Center, S.Rotation.Quaternion(), Proximal, Distal});
    };
    Add(Pelvis, TEXT("pelvis"), TEXT("pelvis"), TEXT("spine_01"), Specs[Pelvis].Center, Specs[SpineLower].Anchor);
    Add(SpineLower, TEXT("spine_01"), TEXT("spine_01"), TEXT("spine_02"), Specs[SpineLower].Anchor, Specs[SpineMid].Anchor);
    Add(SpineMid, TEXT("spine_02"), TEXT("spine_02"), TEXT("spine_03"), Specs[SpineMid].Anchor, Specs[Chest].Anchor);
    Add(Chest, TEXT("spine_03"), TEXT("spine_03"), TEXT("neck_01"), Specs[Chest].Anchor, Specs[Neck].Anchor);
    Add(Neck, TEXT("neck_01"), TEXT("neck_01"), TEXT("head"), Specs[Neck].Anchor, Specs[Head].Anchor);
    Add(Head, TEXT("head"), TEXT("neck_01"), TEXT("head"), Specs[Head].Anchor, Specs[Head].Center);
    Add(LClavicle, TEXT("clavicle_l"), TEXT("clavicle_l"), TEXT("upperarm_l"), Specs[LClavicle].Anchor, Specs[LUpperArm].Anchor);
    Add(RClavicle, TEXT("clavicle_r"), TEXT("clavicle_r"), TEXT("upperarm_r"), Specs[RClavicle].Anchor, Specs[RUpperArm].Anchor);
    Add(LUpperArm, TEXT("upperarm_l"), TEXT("upperarm_l"), TEXT("lowerarm_l"), Specs[LUpperArm].Anchor, Specs[LForearm].Anchor);
    Add(RUpperArm, TEXT("upperarm_r"), TEXT("upperarm_r"), TEXT("lowerarm_r"), Specs[RUpperArm].Anchor, Specs[RForearm].Anchor);
    Add(LForearm, TEXT("lowerarm_l"), TEXT("lowerarm_l"), TEXT("hand_l"), Specs[LForearm].Anchor, Specs[LHand].Anchor);
    Add(LHand, TEXT("hand_l"), TEXT("hand_l"), TEXT("middle_01_l"), Specs[LHand].Anchor, 2.0 * Specs[LHand].Center - Specs[LHand].Anchor);
    Add(RForearm, TEXT("lowerarm_r"), TEXT("lowerarm_r"), TEXT("hand_r"), Specs[RForearm].Anchor, Specs[RHand].Anchor);
    Add(RHand, TEXT("hand_r"), TEXT("hand_r"), TEXT("middle_01_r"), Specs[RHand].Anchor, 2.0 * Specs[RHand].Center - Specs[RHand].Anchor);
    Add(LThigh, TEXT("thigh_l"), TEXT("thigh_l"), TEXT("calf_l"), Specs[LThigh].Anchor, Specs[LShin].Anchor);
    Add(RThigh, TEXT("thigh_r"), TEXT("thigh_r"), TEXT("calf_r"), Specs[RThigh].Anchor, Specs[RShin].Anchor);
    Add(LShin, TEXT("calf_l"), TEXT("calf_l"), TEXT("foot_l"), Specs[LShin].Anchor, Specs[LFoot].Anchor);
    Add(RShin, TEXT("calf_r"), TEXT("calf_r"), TEXT("foot_r"), Specs[RShin].Anchor, Specs[RFoot].Anchor);
    Add(LFoot, TEXT("foot_l"), TEXT("foot_l"), TEXT("ball_l"), Specs[LFoot].Anchor, Specs[LFoot].Anchor + FVector(18,0,-6));
    Add(RFoot, TEXT("foot_r"), TEXT("foot_r"), TEXT("ball_r"), Specs[RFoot].Anchor, Specs[RFoot].Anchor + FVector(18,0,-6));
    if (!RigBridge->Initialize(PoseMesh, HumanoidMesh, Bindings, Specs[Pelvis].Center))
        UE_LOG(LogTemp, Warning, TEXT("Humanoid rig binding failed; debug capsules remain available."));
}
bool AWPPhysicsFighter::IsHinge(int32 Index) const
{
    return Index == LShin || Index == RShin || Index == LForearm || Index == RForearm;
}
void AWPPhysicsFighter::BuildJoints()
{
    for (int32 I=1; I<Count; ++I)
    {
        const auto& S = Specs[I];
        auto* J = NewObject<UPhysicsConstraintComponent>(this);
        AddInstanceComponent(J);
        J->RegisterComponent();
        // Constraint twist is local X; align it with the sagittal-plane hinge axis Y.
        const bool bHinge = IsHinge(I);
        const FQuat JointFrame = GetActorQuat() * FRotator(0,bHinge ? 90.0 : 0.0,0).Quaternion();
        J->SetWorldLocationAndRotation(GetActorTransform().TransformPosition(S.Anchor), JointFrame);
        J->SetDisableCollision(true);
        J->SetLinearXLimit(LCM_Locked, 0);
        J->SetLinearYLimit(LCM_Locked, 0);
        J->SetLinearZLimit(LCM_Locked, 0);
        J->SetAngularSwing1Limit(bHinge ? ACM_Locked : ACM_Limited, S.Swing1);
        J->SetAngularSwing2Limit(bHinge ? ACM_Locked : ACM_Limited, S.Swing2);
        J->SetAngularTwistLimit(ACM_Limited, bHinge ? 50.f : S.Twist);
        J->SetConstrainedComponents(Bodies[S.Parent], NAME_None, Bodies[I], NAME_None);
        if (bHinge)
        {
            // Offset the parent reference by 45 degrees: nominal flexion range -5 to 95.
            // Knee bends posteriorly, elbow anteriorly. Validate signs in Chaos locally.
            const double Direction = (I == LShin || I == RShin) ? 1.0 : -1.0;
            const FVector Axis = JointFrame.GetAxisX();
            const FQuat CenteredFrame = FQuat(Axis, FMath::DegreesToRadians(45.0 * Direction)) * JointFrame;
            const FQuat ParentLocal = Bodies[S.Parent]->GetComponentQuat().Inverse() * CenteredFrame;
            J->SetConstraintReferenceOrientation(EConstraintFrame::Frame1,
                ParentLocal.GetAxisX(), ParentLocal.GetAxisY());
        }
        Joints.Add(J);
    }
}
bool AWPPhysicsFighter::ProbeFoot(int32 Index, FVector& Contact) const
{
    const auto* Foot = Bodies[Index].Get();
    const auto& S = Specs[Index];
    const FVector P = Foot->GetComponentLocation();
    const FVector Axis = Foot->GetUpVector();
    const FVector End = Axis * (S.HalfHeight - S.Radius);
    const FVector Samples[] = {P - End, P, P + End};
    FCollisionQueryParams Params(SCENE_QUERY_STAT_ONLY(WPFootProbe), false, this);
    FVector Sum = FVector::ZeroVector;
    int32 Hits = 0;
    for (const FVector& Sample : Samples)
    {
        FHitResult Hit;
        if (GetWorld()->LineTraceSingleByObjectType(Hit, Sample,
                Sample - FVector(0,0,S.Radius + 3.f),
                FCollisionObjectQueryParams(ECC_WorldStatic), Params)
            && Hit.ImpactNormal.Z > 0.6
            && Foot->GetPhysicsLinearVelocityAtPoint(Sample).Z < 80.0)
        {
            Sum += Hit.ImpactPoint;
            ++Hits;
        }
    }
    if (Hits == 0) return false;
    Contact = Sum / Hits;
    return true;
}
FVector AWPPhysicsFighter::SupportPoint(const FVector& COM) const
{
    if (!bLeftGrounded) return RightSupport;
    if (!bRightGrounded) return LeftSupport;
    const FVector Segment = RightSupport - LeftSupport;
    const FVector Flat(Segment.X, Segment.Y, 0);
    const double LengthSquared = Flat.SizeSquared();
    if (LengthSquared < 1.0) return LeftSupport;
    const double Alpha = FMath::Clamp(FVector::DotProduct(COM - LeftSupport, Flat) / LengthSquared, 0.0, 1.0);
    return LeftSupport + Alpha * Segment;
}
bool AWPPhysicsFighter::HasFiniteBodies() const
{
    for (const auto& Body : Bodies)
    {
        if (!IsValid(Body.Get()) || Body->GetComponentLocation().ContainsNaN()
            || Body->GetComponentQuat().ContainsNaN()
            || Body->GetPhysicsLinearVelocity().ContainsNaN()
            || Body->GetPhysicsAngularVelocityInRadians().ContainsNaN())
            return false;
    }
    return true;
}
void AWPPhysicsFighter::UpdateFallState(float Dt)
{
    if (bFallen) return;
    const FVector P = GetPelvisPosition();
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT_ONLY(WPFallProbe), false, this);
    const bool bFloor = GetWorld()->LineTraceSingleByObjectType(Hit, P,
        P - FVector(0,0,180), FCollisionObjectQueryParams(ECC_WorldStatic), Params);
    const bool bLow = bFloor && P.Z - Hit.ImpactPoint.Z < 48.0;
    const bool bTilted = FVector::DotProduct(Bodies[Chest]->GetUpVector(), FVector::UpVector) < 0.45;
    FallSeconds = bLow || bTilted ? FallSeconds + Dt : 0.f;
    if (FallSeconds >= 0.2f) bFallen = true;
}
FVector AWPPhysicsFighter::CenterOfMass() const
{
    FVector Sum = FVector::ZeroVector; float Mass=0.f;
    for (const auto& Body : Bodies)
    {
        auto* B = Body.Get();
        const float M = B->GetMass();
        Sum += B->GetCenterOfMass()*M; Mass+=M;
    }
    return Mass > 0.f ? Sum/Mass : FVector::ZeroVector;
}
FVector AWPPhysicsFighter::GetPelvisPosition() const
{
    return Bodies.IsValidIndex(Pelvis) ? Bodies[Pelvis]->GetComponentLocation() : GetActorLocation();
}
void AWPPhysicsFighter::UpdateMuscles(float Dt)
{
    const bool bGrounded = bLeftGrounded || bRightGrounded;
    const FVector RawIntent(MoveIntent.X, MoveIntent.Y, 0);
    const double Magnitude = FMath::Min(RawIntent.Size(), 1.0);
    const float SpeedAlpha = static_cast<float>(FMath::Clamp((Magnitude - 0.15) / 0.85, 0.0, 1.0));
    const FVector DesiredDir = RawIntent.GetSafeNormal() * SpeedAlpha;
    if (SpeedAlpha > .12f)
        FacingYaw = FMath::FixedTurn(FacingYaw, static_cast<float>(DesiredDir.Rotation().Yaw), 150.f*Dt);
    GaitPhase = FMath::Fmod(GaitPhase + Dt*(4.f+3.f*SpeedAlpha), 2.f*static_cast<float>(PI));
    const FQuat Facing = FRotator(0,FacingYaw,0).Quaternion();
    const float Wave = FMath::Sin(GaitPhase)*SpeedAlpha;
    FQuat Target[Count];
    for (int32 I=0; I<Count; ++I)
    {
        FRotator Pose = Specs[I].Rotation;
        switch(I)
        {
            case LThigh: Pose.Pitch += 22.f*Wave; break;
            case RThigh: Pose.Pitch -= 22.f*Wave; break;
            case SpineLower: Pose.Pitch += 3.f * SpeedAlpha; break;
            case SpineMid: Pose.Pitch += 5.f * SpeedAlpha; break;
            case Chest: Pose.Pitch += 6.f * SpeedAlpha; break;
            case LUpperArm: Pose.Pitch -= 15.f*Wave; break;
            case RUpperArm: Pose.Pitch += 15.f*Wave; break;
            default: break;
        }
        Target[I] = Facing * Pose.Quaternion();
        if (IsHinge(I))
        {
            const int32 ParentIndex = Specs[I].Parent;
            const bool bKnee = I == LShin || I == RShin;
            const float Flex = bKnee
                ? 8.f + 24.f * FMath::Max(0.f, I == LShin ? -Wave : Wave)
                : 15.f;
            const FQuat Flexion(FVector::RightVector, FMath::DegreesToRadians(
                static_cast<double>(bKnee ? Flex : -Flex)));
            Target[I] = Target[ParentIndex] * Specs[ParentIndex].Rotation.Quaternion().Inverse()
                * Flexion * Specs[I].Rotation.Quaternion();
        }
    }
    if (bUseLegIK && bGrounded && !bFallen && SpeedAlpha > 0.f)
    {
        // Sagittal ankle targets in the nominal pelvis/facing frame; no world-space
        // foot locking or transform changes. Legacy targets remain the fallback.
        auto SolveLeg = [&](int32 Thigh, int32 Shin, int32 Foot, double Phase)
        {
            const double Upper = (Specs[Shin].Anchor - Specs[Thigh].Anchor).Size();
            const double Lower = (Specs[Foot].Anchor - Specs[Shin].Anchor).Size();
            const double Swing = FMath::Sin(Phase);
            const double X = 18.0 * SpeedAlpha * Swing;
            const double Down = Upper + Lower - 1.0 - 10.0 * SpeedAlpha * FMath::Max(0.0, Swing);
            double Side = 0.0;
            if (bUseSpatialLegIK)
            {
                const FQuat Frame = Bodies[Pelvis]->GetComponentQuat() * Specs[Pelvis].Rotation.Quaternion().Inverse();
                const FVector Hip = Bodies[Pelvis]->GetComponentLocation() + Frame.RotateVector(Specs[Thigh].Anchor - Specs[Pelvis].Center);
                const FVector LocalAnkle = Specs[Foot].Rotation.Quaternion().UnrotateVector(Specs[Foot].Anchor - Specs[Foot].Center);
                const FVector Ankle = Bodies[Foot]->GetComponentTransform().TransformPosition(LocalAnkle);
                Side = FMath::Clamp(Frame.UnrotateVector(Ankle - Hip).Y, -18.0, 18.0)
                    * (1.0 - SpeedAlpha * FMath::Max(0.0, Swing));
            }
            const auto IK = WPLegIK::SolveSpatial(X, Side, Down, Upper, Lower);
            if (!IK.Valid) return;
            const FQuat Roll(FVector::ForwardVector, IK.Roll);
            // UE positive rotation around +Y drives the downward leg posteriorly.
            const double Blend = FMath::Clamp(static_cast<double>(SpeedAlpha) * 3.0, 0.0, 1.0);
            Target[Thigh] = FQuat::Slerp(Target[Thigh], Facing * Roll * FQuat(FVector::RightVector, -IK.Thigh) * Specs[Thigh].Rotation.Quaternion(), Blend);
            Target[Shin] = FQuat::Slerp(Target[Shin], Facing * Roll * FQuat(FVector::RightVector, -IK.Thigh + IK.Flex) * Specs[Shin].Rotation.Quaternion(), Blend);
            Target[Foot] = FQuat::Slerp(Target[Foot], Facing * Specs[Foot].Rotation.Quaternion(), Blend);
        };
        SolveLeg(LThigh, LShin, LFoot, GaitPhase);
        SolveLeg(RThigh, RShin, RFoot, GaitPhase + PI);
    }
    if (bUseStanceFeedback && (bLeftGrounded != bRightGrounded) && !bFallen)
    {
        // Raycast contact is only a proximity proxy. Actual load gating is tested separately
        // in the Godot diagnostic; do not infer normal force from this trace.
        auto* PelvisBody = Bodies[Pelvis].Get();
        const FQuat Frame = PelvisBody->GetComponentQuat() * Specs[Pelvis].Rotation.Quaternion().Inverse();
        auto SupportLeg = [&](int32 Thigh, int32 Shin, int32 Foot, bool bContact)
        {
            auto* FootBody = Bodies[Foot].Get();
            if (bContact)
            {
                const FVector Hip = PelvisBody->GetComponentLocation() + Frame.RotateVector(Specs[Thigh].Anchor - Specs[Pelvis].Center);
                const FVector LocalAnkle = Specs[Foot].Rotation.Quaternion().UnrotateVector(Specs[Foot].Anchor - Specs[Foot].Center);
                const FVector Ankle = FootBody->GetComponentTransform().TransformPosition(LocalAnkle);
                const FVector Delta = Frame.UnrotateVector(Ankle - Hip);
                const auto IK = WPLegIK::SolveSpatial(Delta.X, Delta.Y, -Delta.Z + 1.5,
                    (Specs[Shin].Anchor - Specs[Thigh].Anchor).Size(),
                    (Specs[Foot].Anchor - Specs[Shin].Anchor).Size());
                if (IK.Valid)
                {
                    const FQuat Roll(FVector::ForwardVector, IK.Roll);
                    Target[Thigh] = FQuat::Slerp(Target[Thigh], Frame * Roll * FQuat(FVector::RightVector, -IK.Thigh) * Specs[Thigh].Rotation.Quaternion(), 0.15);
                    Target[Shin] = FQuat::Slerp(Target[Shin], Frame * Roll * FQuat(FVector::RightVector, -IK.Thigh + IK.Flex) * Specs[Shin].Rotation.Quaternion(), 0.15);
                    Target[Foot] = FQuat::Slerp(Target[Foot], Facing * Specs[Foot].Rotation.Quaternion(), 0.15);
                }
            }
            else
            {
                // Only near the other support's ground height; never add a net lift force.
                const FVector Support = Foot == LFoot ? RightSupport : LeftSupport;
                const double Height = FootBody->GetComponentLocation().Z - Support.Z;
                if (Height >= 0.0 && Height < 25.0)
                {
                    const double Damping = WPStanceControl::LandingDampingN(
                        FootBody->GetPhysicsLinearVelocity().Z * 0.01,
                        PelvisBody->GetPhysicsLinearVelocity().Z * 0.01);
                    const FVector PairForce(0, 0, Damping * 100.0); // N -> kg cm/s²
                    FootBody->AddForce(PairForce);
                    PelvisBody->AddForce(-PairForce);
                }
            }
        };
        SupportLeg(LThigh, LShin, LFoot, bLeftGrounded);
        SupportLeg(RThigh, RShin, RFoot, bRightGrounded);
    }
    // Internal joint motor: equal and opposite torques, not transform snapping.
    const float Scale = bFallen ? 0.15f : (bGrounded ? 1.f : 0.35f);
    ApplyJointMotors(Target, Scale, false);
    if (!bGrounded || bFallen) return;
    auto* P = Bodies[Pelvis].Get();
    // External, bounded balance assist: deliberately not a foot-only locomotion solver.
    const FVector OrientError = RotationError(Target[Pelvis], P->GetComponentQuat());
    if (bUsePostureProfile)
    {
        // Deliberate external ground-gated balance assistance. The body remains simulated.
        P->AddTorqueInRadians(ClampMagnitude(700000.f * OrientError
            - 100000.f * P->GetPhysicsAngularVelocityInRadians(), 650000.f));
        auto* Torso = Bodies[Chest].Get();
        const FVector TorsoError = RotationError(Target[Chest], Torso->GetComponentQuat());
        Torso->AddTorqueInRadians(ClampMagnitude(1000000.f * TorsoError
            - 120000.f * Torso->GetPhysicsAngularVelocityInRadians(), 750000.f));
    }
    else
    {
        P->AddTorqueInRadians(ClampMagnitude(Scale * (MuscleStiffness * OrientError
            - MuscleDamping * P->GetPhysicsAngularVelocityInRadians()), MaxJointTorque));
    }
    const FVector COM = CenterOfMass();
    const FVector Support = SupportPoint(COM);
    FVector Offset = Support - COM;
    Offset.Z = 0;
    // Reduce centering correction while moving so it does not entirely oppose the gait.
    const float Centering = FMath::Lerp(1800.f, 650.f, SpeedAlpha);
    const FVector V = P->GetPhysicsLinearVelocity();
    FVector Force = (DesiredDir.GetClampedToMaxSize(1.f)*MaxSpeed-FVector(V.X,V.Y,0))*650.f
        + ClampMagnitude(Offset,35.f)*Centering;
    if (bUseStanceFeedback && (bLeftGrounded != bRightGrounded))
    {
        // Mass-weighted horizontal velocity, damped against the current support estimate.
        FVector COMVelocity = FVector::ZeroVector;
        double TotalMass = 0.0;
        for (const auto& Body : Bodies)
        {
            const double M = Body->GetMass();
            COMVelocity += Body->GetPhysicsLinearVelocity() * M;
            TotalMass += M;
        }
        if (TotalMass > 0.0) COMVelocity /= TotalMass;
        COMVelocity.Z = 0.0;
        const double SpeedScale = bLeftGrounded && bRightGrounded ? 1.0 : 0.55;
        Force = ClampMagnitude(Offset, 25.f) * 1600.f
            + (DesiredDir * MaxSpeed * SpeedScale - COMVelocity) * 650.f;
    }
    P->AddForce(ClampMagnitude(Force, 65000.f));
}
void AWPPhysicsFighter::ApplyJointMotors(const FQuat* Target, float Scale, bool bStride)
{
    for (int32 I=1; I<Count; ++I)
    {
        auto* Child = Bodies[I].Get();
        auto* Parent = Bodies[Specs[I].Parent].Get();
        FQuat Relative = Target[Specs[I].Parent].Inverse() * Target[I];
        if (!bStride && bUseAnimationReference && (bLeftGrounded || bRightGrounded) && !bFallen && AnimationReferenceAge <= 0.15f)
        {
            if (const FQuat* Reference = AnimationJointTargets.Find(Specs[I].Name))
                Relative = FQuat::Slerp(Relative, *Reference, AnimationReferenceWeight);
        }
        const FQuat Wanted = Parent->GetComponentQuat() * Relative;
        const FVector Error = RotationError(Wanted, Child->GetComponentQuat());
        const FVector RelOmega = Child->GetPhysicsAngularVelocityInRadians()-Parent->GetPhysicsAngularVelocityInRadians();
        // Separate torso, legs and smaller joints; validated only in the independent probe.
        const float Gain = Specs[I].MotorScale;
        float Kp = MuscleStiffness;
        float Kd = MuscleDamping;
        float TorqueLimit = MaxJointTorque;
        if (bStride)
        {
            const bool bLeg=I==LThigh || I==RThigh || I==LShin || I==RShin;
            const auto PD = (I==Head || I==Neck) ? WPStride::Cervical :
                (I==SpineLower || I==SpineMid || I==Chest) ? WPStride::Spine :
                bLeg ? WPStride::Leg : (I==LFoot || I==RFoot) ? WPStride::Ankle : WPStride::Small;
            Kp = static_cast<float>(PD.Spring*10000.);
            Kd = static_cast<float>(PD.Damping*10000.);
            TorqueLimit = static_cast<float>(PD.Limit*10000.);
        }
        else if (bUsePostureProfile)
        {
            const float Multiplier = FMath::Clamp(PostureMultiplier, .5f, 2.f);
            if (I == SpineLower || I == SpineMid || I == Chest)
            {
                Kp = 450000.f * Multiplier;
                Kd = 90000.f;
                TorqueLimit = 450000.f * Multiplier;
            }
            else if (I == LThigh || I == RThigh || I == LShin || I == RShin || I == LFoot || I == RFoot)
            {
                Kp = 400000.f * Multiplier;
                Kd = 70000.f;
                TorqueLimit = 450000.f * Multiplier;
            }
            else
            {
                Kp = 220000.f;
                Kd = 40000.f;
                TorqueLimit = 180000.f;
            }
        }
        FVector MotorTorque = Scale * Gain * (Kp * Error - Kd * RelOmega);
        if (IsHinge(I))
        {
            const FVector RestAxis = Specs[Specs[I].Parent].Rotation.Quaternion().UnrotateVector(FVector::RightVector);
            const FVector HingeAxis = Parent->GetComponentQuat().RotateVector(RestAxis);
            MotorTorque = HingeAxis * FVector::DotProduct(MotorTorque, HingeAxis);
        }
        const FVector Torque = ClampMagnitude(MotorTorque, TorqueLimit * Gain);
        Child->AddTorqueInRadians(Torque);
        Parent->AddTorqueInRadians(-Torque);
    }
}
void AWPPhysicsFighter::ClearStride()
{
    StrideState = {};
    PreviousStrideDt = 0.;
    PendingFootImpulse[0]=PendingFootImpulse[1]=0.;
    // Only the flat sandbox floor is supported. Never infer a ground level from an airborne foot.
    FHitResult Hit;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT_ONLY(WPStrideFloor), false, this);
    bStrideFloorValid = GetWorld()->LineTraceSingleByObjectType(Hit,
        SpawnOrigin+FVector(0,0,50), SpawnOrigin-FVector(0,0,50),
        FCollisionObjectQueryParams(ECC_WorldStatic), Query) && Hit.ImpactNormal.Z>.99;
    if (bStrideFloorValid) StrideFloorZ=Hit.ImpactPoint.Z;
    else UE_LOG(LogTemp, Warning, TEXT("WPStride disabled until reset on flat ground"));
}

void AWPPhysicsFighter::NotifyHit(UPrimitiveComponent* MyComp, AActor* Other, UPrimitiveComponent* OtherComp,
    bool bSelfMoved, FVector HitLocation, FVector HitNormal, FVector NormalImpulse, const FHitResult& Hit)
{
    Super::NotifyHit(MyComp,Other,OtherComp,bSelfMoved,HitLocation,HitNormal,NormalImpulse,Hit);
    if (!bStrideMode || bLimp || bFallen || !bStrideFloorValid || Bodies.Num()!=Count ||
        !OtherComp || OtherComp->GetCollisionObjectType()!=ECC_WorldStatic || HitNormal.Z<.95 ||
        FMath::Abs(HitLocation.Z-StrideFloorZ)>4. || !FMath::IsFinite(NormalImpulse.Z)) return;
    const int32 Side=MyComp==Bodies[LFoot].Get()?0:(MyComp==Bodies[RFoot].Get()?1:INDEX_NONE);
    if (Side!=INDEX_NONE) PendingFootImpulse[Side]+=FMath::Abs(NormalImpulse.Z)*.01;
}

void AWPPhysicsFighter::UpdateStride(float Dt)
{
    // Experimental, untested in Chaos. Body hits are frame-aggregated impulse estimates.
    if (!bStrideFloorValid || !(Dt>0.f && Dt<=.05f))
    {
        PendingFootImpulse[0]=PendingFootImpulse[1]=PreviousStrideDt=0.;
        StrideState={};
        return;
    }
    const FQuat Frame=FRotator(0,FacingYaw,0).Quaternion();
    const FVector Origin(SpawnOrigin.X,SpawnOrigin.Y,StrideFloorZ);
    const auto Local=[&Frame](FVector Value)
    {
        const FVector V=Frame.UnrotateVector(Value)*.01;
        return WPStride::Vec{V.X,V.Y,V.Z};
    };
    const auto Force=[&Frame](WPStride::Vec V)
    {
        return Frame.RotateVector(FVector(V.X,V.Y,V.Z))*100.;
    };
    auto* P=Bodies[Pelvis].Get();
    WPStride::Sample Sample;
    Sample.Pelvis={Local(P->GetComponentLocation()-Origin),Local(P->GetPhysicsLinearVelocity())};
    Sample.Speed=FMath::Clamp((MoveIntent.X-.15)/.85,0.,1.)*.55;
    Sample.Dt=Dt;
    for (int32 J=0; J<2; ++J)
    {
        const int32 Index=J==0?LFoot:RFoot;
        const auto* Foot=Bodies[Index].Get();
        auto& F=Sample.Feet[J];
        F.Position=Local(Foot->GetComponentLocation()-Origin);
        F.Velocity=Local(Foot->GetPhysicsLinearVelocity());
        const auto& Shape=Specs[Index];
        F.Clearance=F.Position.Z-.01*(Shape.Radius+
            (Shape.HalfHeight-Shape.Radius)*FMath::Abs(Foot->GetUpVector().Z));
        F.Contact=PendingFootImpulse[J]>0. && (J==0?bLeftGrounded:bRightGrounded);
        F.Load=F.Contact && PreviousStrideDt>0. ? PendingFootImpulse[J]/PreviousStrideDt : 0.;
        PendingFootImpulse[J]=0.;
    }
    PreviousStrideDt=Dt;
    const int32 Aborts=StrideState.Aborts;
    const auto C=WPStride::Advance(StrideState,Sample);
    if (C.Landed>=0 || StrideState.Aborts!=Aborts)
        UE_LOG(LogTemp,Display,TEXT("WPStride landed=%d steps=%d closing=%d aborts=%d peak_cm=%.2f"),
            C.Landed,StrideState.Landings,StrideState.Closings,StrideState.Aborts,StrideState.Peak*100.);
    FQuat Target[Count];
    for (int32 I=0; I<Count; ++I) Target[I]=Frame*Specs[I].Rotation.Quaternion();
    if (C.Supported)
    {
        P->AddForce(Force(C.Drive));
        for (int32 J=0; J<2; ++J)
        {
            const int32 Thigh=J==0?LThigh:RThigh;
            const int32 Shin=J==0?LShin:RShin;
            const int32 Foot=J==0?LFoot:RFoot;
            const auto& IK=C.Leg[J];
            const FQuat Plane=Frame*FQuat(FVector::ForwardVector,IK.Roll);
            Target[Thigh]=Plane*FQuat(FVector::RightVector,-IK.Thigh);
            Target[Shin]=Plane*FQuat(FVector::RightVector,IK.Flex-IK.Thigh);
            const double Arm=J==0?C.ArmSwing:-C.ArmSwing;
            Target[J==0?LUpperArm:RUpperArm]=Frame*FQuat(FVector::RightVector,-Arm);
            Target[J==0?LForearm:RForearm]=Frame*FQuat(FVector::RightVector,-Arm-.28);
            Target[J==0?LHand:RHand]=Target[J==0?LForearm:RForearm];
            const FVector Pair=Force(C.Force[J]);
            Bodies[Foot]->AddForce(Pair);
            P->AddForce(-Pair);
        }
        for (int32 I : {Pelvis,Chest})
        {
            auto* B=Bodies[I].Get();
            const auto& PD=WPStride::Upright;
            const FVector Torque=RotationError(Target[I],B->GetComponentQuat())*PD.Spring
                - B->GetPhysicsAngularVelocityInRadians()*PD.Damping;
            B->AddTorqueInRadians(Torque.GetClampedToMaxSize(PD.Limit)*10000.);
        }
    }
    ApplyJointMotors(Target,1.f,true);
}

void AWPPhysicsFighter::ClearAnimationJointTargets()
{
    AnimationJointTargets.Reset();
    AnimationReferenceWeight = 0.f;
    AnimationReferenceAge = 1.f;
}
void AWPPhysicsFighter::SetAnimationJointTargets(const TMap<FName, FQuat>& Targets, float Weight)
{
    ClearAnimationJointTargets();
    if (!FMath::IsFinite(Weight) || Weight <= 0.f) return;
    for (int32 I=1; I<Count; ++I)
    {
        const FQuat* Input = Targets.Find(Specs[I].Name);
        if (!Input || Input->ContainsNaN() || !Input->IsNormalized()) continue;
        const FQuat Rest = Specs[Specs[I].Parent].Rotation.Quaternion().Inverse() * Specs[I].Rotation.Quaternion();
        const double Angle = Rest.AngularDistance(*Input);
        const double Limit = FMath::DegreesToRadians(IsHinge(I) ? 85.0 : 45.0);
        const double Alpha = Angle > Limit ? Limit / Angle : 1.0;
        AnimationJointTargets.Add(Specs[I].Name, FQuat::Slerp(Rest, *Input, Alpha));
    }
    AnimationReferenceWeight = FMath::Clamp(Weight, 0.f, 1.f);
    AnimationReferenceAge = 0.f;
}
void AWPPhysicsFighter::Tick(float Dt)
{
    Super::Tick(Dt);
    AnimationReferenceAge += FMath::Max(0.f, Dt);
    if (AnimationReferenceAge > 0.15f && !AnimationJointTargets.IsEmpty()) ClearAnimationJointTargets();
    if (Bodies.Num()!=Count) return;
    if (!HasFiniteBodies())
    {
        if (!bPhysicsFault)
            UE_LOG(LogTemp, Error, TEXT("WrestlingPhysics: non-finite body state; motors disabled. Reset required."));
        bPhysicsFault = true;
        return;
    }
    if (bPhysicsFault) return;
    bLeftGrounded = ProbeFoot(LFoot, LeftSupport);
    bRightGrounded = ProbeFoot(RFoot, RightSupport);
    UpdateFallState(FMath::Min(Dt,.05f));
    if (bStrideMode)
    {
        if (!bLimp && !bFallen) UpdateStride(Dt);
        else PendingFootImpulse[0]=PendingFootImpulse[1]=0.;
    }
    else if (!bLimp) UpdateMuscles(FMath::Min(Dt,.05f));
    UpdateCamera();
    if (bDrawDebug)
    {
        const FColor Color=bLimp?FColor::Red:(bFallen?FColor::Orange:FColor::Cyan);
        for (int32 I=0; I<Count; ++I)
        {
            auto* B=Bodies[I].Get();
            DrawDebugCapsule(GetWorld(), B->GetComponentLocation(), Specs[I].HalfHeight,
                Specs[I].Radius, B->GetComponentQuat(), Color, false, -1, 0, 1.5f);
        }
        const FVector COM = CenterOfMass();
        DrawDebugSphere(GetWorld(), COM, 5.f, 12, FColor::Yellow, false, -1);
        if (bLeftGrounded) DrawDebugSphere(GetWorld(), LeftSupport, 4.f, 12, FColor::Blue, false, -1);
        if (bRightGrounded) DrawDebugSphere(GetWorld(), RightSupport, 4.f, 12, FColor::Blue, false, -1);
        if (bLeftGrounded && bRightGrounded)
            DrawDebugLine(GetWorld(), LeftSupport, RightSupport, FColor::Blue, false, -1, 0, 2.f);
        if (bLeftGrounded || bRightGrounded)
            DrawDebugLine(GetWorld(), COM, SupportPoint(COM), FColor::Yellow, false, -1, 0, 1.f);
        if (bDrawKneeDebug)
        {
            // Diagnostics only: measured posterior flexion in thigh-local rest coordinates.
            // Verify sign and constraints in Chaos; no motor/limit changes here.
            auto DrawKnee = [&](int32 Thigh, int32 Shin)
            {
                const auto* ThighBody = Bodies[Thigh].Get();
                const auto* ShinBody = Bodies[Shin].Get();
                const FVector LocalDown = ThighBody->GetComponentQuat().UnrotateVector(-ShinBody->GetUpVector());
                const auto Bend = WPKneeCalibration::Measure(LocalDown.X, LocalDown.Y, -LocalDown.Z);
                if (!Bend.Valid) return;
                const FVector LocalAnchor = Specs[Thigh].Rotation.Quaternion().UnrotateVector(Specs[Shin].Anchor-Specs[Thigh].Center);
                const FVector Anchor = ThighBody->GetComponentTransform().TransformPosition(LocalAnchor);
                DrawDebugString(GetWorld(), Anchor + FVector(0,0,8),
                    FString::Printf(TEXT("Knee %.1f deg / lateral %.2f"), Bend.FlexDegrees, Bend.LateralFraction),
                    nullptr, FColor::Cyan, 0.f);
            };
            DrawKnee(LThigh, LShin);
            DrawKnee(RThigh, RShin);
        }
        if (bDrawCaptureDebug && (bLeftGrounded || bRightGrounded))
        {
            // Debug only: mass-weighted velocity and the height above raycast support.
            // Neither raycasts nor the projected capture point prove a loaded foot.
            FVector Momentum = FVector::ZeroVector;
            double Mass = 0.0;
            for (const auto& Body : Bodies)
            {
                const double M = Body->GetMass();
                Momentum += Body->GetPhysicsLinearVelocity() * M;
                Mass += M;
            }
            const FVector Support = SupportPoint(COM);
            const double Horizon = WPStanceControl::CaptureHorizonSeconds((COM.Z - Support.Z) * 0.01);
            if (Mass > 0.0 && Horizon > 0.0)
            {
                FVector Capture = COM + Momentum / Mass * Horizon;
                Capture.Z = Support.Z + 2.0;
                DrawDebugSphere(GetWorld(), Capture, 4.f, 12, FColor::Magenta, false, -1);
                DrawDebugLine(GetWorld(), Capture, SupportPoint(Capture), FColor::Magenta, false, -1, 0, 1.f);
            }
        }
        for (int32 I=1; I<Count; ++I)
        {
            const auto& S=Specs[I];
            const FVector LocalAnchor=Specs[S.Parent].Rotation.Quaternion().UnrotateVector(S.Anchor-Specs[S.Parent].Center);
            const FVector Anchor=Bodies[S.Parent]->GetComponentTransform().TransformPosition(LocalAnchor);
            DrawDebugPoint(GetWorld(), Anchor, 6.f, FColor::Green, false, -1);
        }
    }
}
void AWPPhysicsFighter::UpdateCamera()
{
    const FVector Focus = GetPelvisPosition()+FVector(0,0,25);
    Camera->SetWorldLocation(Focus+FVector(-330,-430,240));
    Camera->SetWorldRotation((Focus-Camera->GetComponentLocation()).Rotation());
}
void AWPPhysicsFighter::SetMoveIntent(const FVector2D& Intent)
{
    MoveIntent=Intent.SizeSquared()>1.f ? Intent.GetSafeNormal() : Intent;
}
void AWPPhysicsFighter::MoveForward(float Value) { MoveIntent.X=Value; }
void AWPPhysicsFighter::MoveRight(float Value) { MoveIntent.Y=Value; }
void AWPPhysicsFighter::ToggleLimp()
{
    bLimp=!bLimp;
    if (bStrideMode) ClearStride();
}
void AWPPhysicsFighter::ApplyTestImpulse(const FVector& Impulse)
{
    if (Bodies.IsValidIndex(Chest)) Bodies[Chest]->AddImpulse(Impulse);
}
void AWPPhysicsFighter::OnImpact() { ApplyTestImpulse(FVector(0,6500,1800)); }
void AWPPhysicsFighter::OnReset() { ResetAt(SpawnOrigin); }
void AWPPhysicsFighter::ResetAt(const FVector& Position)
{
    // Teleport all bodies as a single reset operation; never used in locomotion.
    ClearAnimationJointTargets();
    SpawnOrigin=Position; bFallen=false; bLimp=false; GaitPhase=0; MoveIntent=FVector2D::ZeroVector;
    FacingYaw=GetActorRotation().Yaw;
    bPhysicsFault = false;
    if (bStrideMode) ClearStride();
    FallSeconds = 0.f;
    bLeftGrounded = bRightGrounded = false;
    for (int32 I=0; I<Bodies.Num(); ++I)
    {
        auto* B=Bodies[I].Get();
        B->SetWorldLocationAndRotation(Position+GetActorQuat().RotateVector(Specs[I].Center),
            GetActorQuat()*Specs[I].Rotation.Quaternion(), false, nullptr, ETeleportType::ResetPhysics);
        B->SetPhysicsLinearVelocity(FVector::ZeroVector);
        B->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
        B->WakeAllRigidBodies();
    }
}
void AWPPhysicsFighter::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis("MoveForward",this,&AWPPhysicsFighter::MoveForward);
    Input->BindAxis("MoveRight",this,&AWPPhysicsFighter::MoveRight);
    Input->BindAction("ToggleLimp",IE_Pressed,this,&AWPPhysicsFighter::ToggleLimp);
    Input->BindAction("Impact",IE_Pressed,this,&AWPPhysicsFighter::OnImpact);
    Input->BindAction("Reset",IE_Pressed,this,&AWPPhysicsFighter::OnReset);
}
