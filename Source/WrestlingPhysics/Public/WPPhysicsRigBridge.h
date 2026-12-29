// EXPERIMENTAL: UE import and runtime tests pending.
#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WPPhysicsRigBridge.generated.h"

class UCapsuleComponent;
class UPoseableMeshComponent;
class USkeletalMesh;

// Rest positions are in the physics actor's local space, in cm.
struct FWPRigBinding
{
    FName Bone;
    FName DirectionFrom;
    FName DirectionTo;
    UCapsuleComponent* Body = nullptr;
    FVector BodyCenter;
    FQuat RestBodyRotation;
    FVector Proximal;
    FVector Distal;
};

UCLASS()
class WRESTLINGPHYSICS_API UWPPhysicsRigBridge : public UActorComponent
{
    GENERATED_BODY()
public:
    UWPPhysicsRigBridge();
    bool Initialize(UPoseableMeshComponent* InMesh, USkeletalMesh* Asset,
        const TArray<FWPRigBinding>& Bindings, FVector InRestPelvisCenter);
    virtual void TickComponent(float DeltaTime, ELevelTick TickType,
        FActorComponentTickFunction* ThisTickFunction) override;
private:
    struct FCalibratedBinding
    {
        TWeakObjectPtr<UCapsuleComponent> Body;
        FVector LocalAnchor;
        FQuat LocalRotation;
    };
    UPROPERTY() TObjectPtr<UPoseableMeshComponent> Mesh;
    TArray<FTransform> ReferenceLocal;
    TArray<FTransform> ComponentPose;
    TArray<int32> Parents;
    TMap<int32, FCalibratedBinding> MappedBones;
    FVector RestPelvisCenter = FVector::ZeroVector;
    TWeakObjectPtr<UCapsuleComponent> PelvisBody;
    void UpdatePose();
};
