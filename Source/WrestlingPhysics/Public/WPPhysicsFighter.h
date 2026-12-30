// EXPERIMENTAL: not compiled or run with Unreal Engine.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "WPStride.h"
#include "WPPhysicsFighter.generated.h"

class UCapsuleComponent;
class UPhysicsConstraintComponent;
class UCameraComponent;
class UPoseableMeshComponent;
class USkeletalMesh;
class UWPPhysicsRigBridge;

UCLASS()
class WRESTLINGPHYSICS_API AWPPhysicsFighter : public APawn
{
    GENERATED_BODY()
public:
    AWPPhysicsFighter();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    virtual void NotifyHit(UPrimitiveComponent* MyComp, AActor* Other, UPrimitiveComponent* OtherComp,
        bool bSelfMoved, FVector HitLocation, FVector HitNormal, FVector NormalImpulse, const FHitResult& Hit) override;
    void SetMoveIntent(const FVector2D& Intent);
    void ToggleLimp();
    void ApplyTestImpulse(const FVector& Impulse);
    FVector GetPelvisPosition() const;
    void ResetAt(const FVector& Position);
    // Game-thread input from a future calibrated animation adapter; names are physics bodies,
    // rotations are parent-body-relative (not raw skeleton bone transforms).
    void SetAnimationJointTargets(const TMap<FName, FQuat>& Targets, float Weight);
    void ClearAnimationJointTargets();

    UPROPERTY(EditAnywhere, Category="Physics|Tuning") float MuscleStiffness = 180000.f;
    UPROPERTY(EditAnywhere, Category="Physics|Tuning") float MuscleDamping = 10000.f;
    UPROPERTY(EditAnywhere, Category="Physics|Tuning") float MaxJointTorque = 180000.f;
    UPROPERTY(EditAnywhere, Category="Physics|Tuning") float MaxSpeed = 180.f;
    // Experimental diagnostic-derived profile; toggle off to compare the original PD gains.
    UPROPERTY(EditAnywhere, Category="Physics|Posture") bool bUsePostureProfile = true;
    UPROPERTY(EditAnywhere, Category="Physics|Posture", meta=(ClampMin="0.5", ClampMax="2.0"))
    float PostureMultiplier = 1.5f;
    // Experimental sagittal IK target generator; disabled until Chaos tests pass.
    UPROPERTY(EditAnywhere, Category="Physics|Locomotion") bool bUseLegIK = false;
    UPROPERTY(EditAnywhere, Category="Physics|Locomotion") bool bUseSpatialLegIK = false;
    // Raycast-supported experimental feedback; not a measured-load controller.
    UPROPERTY(EditAnywhere, Category="Physics|Locomotion") bool bUseStanceFeedback = false;
    UPROPERTY(EditAnywhere, Category="Physics|Locomotion") bool bUseAnimationReference = false;
    UPROPERTY(EditAnywhere, Category="Physics|Tuning") bool bDrawDebug = true;
    // Diagnostic only: estimated capture point, raycast support, no force changes.
    UPROPERTY(EditAnywhere, Category="Physics|Tuning") bool bDrawCaptureDebug = false;
    UPROPERTY(EditAnywhere, Category="Physics|Tuning") bool bDrawKneeDebug = false;
    UPROPERTY(EditAnywhere, Category="Physics|Rig") TObjectPtr<USkeletalMesh> HumanoidMesh;
private:
    enum Part : int32
    {
        Pelvis, SpineLower, SpineMid, Chest, Neck, Head,
        LClavicle, LUpperArm, LForearm, LHand,
        RClavicle, RUpperArm, RForearm, RHand,
        LThigh, LShin, LFoot, RThigh, RShin, RFoot, Count
    };
    struct FPartDesc
    {
        FName Name;
        FVector Center;
        FRotator Rotation;
        float Radius, HalfHeight, Mass;
        int32 Parent;
        FVector Anchor;
        float Swing1, Swing2, Twist;
        float MotorScale;
    };
    static const FPartDesc Specs[Count];
    UPROPERTY() TArray<TObjectPtr<UCapsuleComponent>> Bodies;
    UPROPERTY() TArray<TObjectPtr<UPhysicsConstraintComponent>> Joints;
    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    UPROPERTY() TObjectPtr<UPoseableMeshComponent> PoseMesh;
    UPROPERTY() TObjectPtr<UWPPhysicsRigBridge> RigBridge;
    TMap<FName, FQuat> AnimationJointTargets;
    float AnimationReferenceWeight = 0.f;
    float AnimationReferenceAge = 1.f;
    FVector2D MoveIntent = FVector2D::ZeroVector;
    float FacingYaw = 0.f;
    float GaitPhase = 0.f;
    bool bLimp = false;
    bool bFallen = false;
    bool bPhysicsFault = false;
    float FallSeconds = 0.f;
    FVector LeftSupport = FVector::ZeroVector;
    FVector RightSupport = FVector::ZeroVector;
    bool bLeftGrounded = false;
    bool bRightGrounded = false;
    FVector SpawnOrigin = FVector::ZeroVector;
    void BuildBody();
    void BuildJoints();
    void SetupHumanoidRig();
    // Explicit -WPStride sandbox mode only. No fallback from missing impacts to raycast load.
    WPStride::State StrideState;
    bool bStrideMode = false;
    bool bStrideFloorValid = false;
    double StrideFloorZ = 0.0;
    double PendingFootImpulse[2] = {};
    double PreviousStrideDt = 0.0;
    void ClearStride();
    void UpdateStride(float Dt);
    void ApplyJointMotors(const FQuat* Target, float Scale, bool bStride);
    void UpdateMuscles(float DeltaSeconds);
    bool ProbeFoot(int32 Index, FVector& Contact) const;
    bool IsHinge(int32 Index) const;
    FVector SupportPoint(const FVector& COM) const;
    bool HasFiniteBodies() const;
    void UpdateFallState(float DeltaSeconds);
    FVector CenterOfMass() const;
    void UpdateCamera();
    void MoveForward(float Value);
    void MoveRight(float Value);
    void OnReset();
    void OnImpact();
};
