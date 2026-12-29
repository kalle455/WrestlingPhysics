// EXPERIMENTAL: no Unreal build has been run.
#include "WPPhysicsRigBridge.h"
#include "Components/CapsuleComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "ReferenceSkeleton.h"
#include "GameFramework/Actor.h"

UWPPhysicsRigBridge::UWPPhysicsRigBridge()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
    PrimaryComponentTick.TickGroup = TG_PostPhysics;
}
bool UWPPhysicsRigBridge::Initialize(UPoseableMeshComponent* InMesh, USkeletalMesh* Asset,
    const TArray<FWPRigBinding>& Bindings, FVector InRestPelvisCenter)
{
    SetComponentTickEnabled(false);
    if (!IsValid(InMesh) || !IsValid(Asset) || Bindings.Num() == 0) return false;

    const FReferenceSkeleton& Skeleton = Asset->GetRefSkeleton();
    ReferenceLocal = Skeleton.GetRefBonePose();
    const int32 Count = ReferenceLocal.Num();
    if (Count == 0) return false;
    Parents.SetNum(Count);
    TArray<FTransform> ReferenceComponent;
    ReferenceComponent.SetNum(Count);
    for (int32 I = 0; I < Count; ++I)
    {
        const int32 Parent = Skeleton.GetParentIndex(I);
        if (Parent >= I) return false;
        Parents[I] = Parent;
        ReferenceComponent[I] = Parent == INDEX_NONE ? ReferenceLocal[I]
            : ReferenceLocal[I] * ReferenceComponent[Parent];
    }

    MappedBones.Reset();
    for (const FWPRigBinding& Binding : Bindings)
    {
        const int32 Index = Skeleton.FindBoneIndex(Binding.Bone);
        const int32 From = Skeleton.FindBoneIndex(Binding.DirectionFrom);
        const int32 To = Skeleton.FindBoneIndex(Binding.DirectionTo);
        if (!ReferenceComponent.IsValidIndex(Index) || !ReferenceComponent.IsValidIndex(From)
            || !ReferenceComponent.IsValidIndex(To) || !IsValid(Binding.Body))
        {
            UE_LOG(LogTemp, Warning, TEXT("Rig binding missing: %s"), *Binding.Bone.ToString());
            return false;
        }
        const FVector RefAxis = (ReferenceComponent[To].GetLocation()
            - ReferenceComponent[From].GetLocation()).GetSafeNormal();
        const FVector BodyAxis = (Binding.Distal - Binding.Proximal).GetSafeNormal();
        if (RefAxis.IsNearlyZero() || BodyAxis.IsNearlyZero()) return false;
        const FQuat Align = FQuat::FindBetweenNormals(RefAxis, BodyAxis);
        FCalibratedBinding Calibrated;
        Calibrated.Body = Binding.Body;
        Calibrated.LocalAnchor = Binding.RestBodyRotation.UnrotateVector(
            Binding.Proximal - Binding.BodyCenter);
        Calibrated.LocalRotation = (Binding.RestBodyRotation.Inverse() * Align
            * ReferenceComponent[Index].GetRotation()).GetNormalized();
        MappedBones.Add(Index, Calibrated);
        if (Binding.Bone == FName(TEXT("pelvis"))) PelvisBody = Binding.Body;
    }
    if (!PelvisBody.IsValid()) return false;

    RestPelvisCenter = InRestPelvisCenter;
    ComponentPose.SetNum(Count);
    Mesh = InMesh;
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetSkeletalMesh(Asset, true);
    Mesh->RefreshBoneTransforms(nullptr);
    if (Mesh->BoneSpaceTransforms.Num() != Count)
    {
        UE_LOG(LogTemp, Warning, TEXT("Rig pose array does not match reference skeleton."));
        Mesh->SetVisibility(false);
        return false;
    }
    Mesh->SetVisibility(true);
    UpdatePose();
    SetComponentTickEnabled(true);
    return true;
}
void UWPPhysicsRigBridge::TickComponent(float DeltaTime, ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    UpdatePose();
}
void UWPPhysicsRigBridge::UpdatePose()
{
    if (!IsValid(Mesh) || !PelvisBody.IsValid()) return;
    if (Mesh->BoneSpaceTransforms.Num() != ReferenceLocal.Num()) return;
    // Keep render bounds centered on the moving fighter; do not move any Chaos body.
    const FQuat Facing = GetOwner()->GetActorQuat();
    const FVector Origin = PelvisBody->GetComponentLocation() - Facing.RotateVector(RestPelvisCenter);
    if (Origin.ContainsNaN()) return;
    Mesh->SetWorldLocationAndRotation(Origin, Facing);
    const FTransform MeshToWorld = Mesh->GetComponentTransform();

    for (const auto& Entry : MappedBones)
    {
        const auto* Body = Entry.Value.Body.Get();
        if (!IsValid(Body) || Body->GetComponentTransform().ContainsNaN()) return;
    }
    // Compute parent-first. Unmapped bones retain reference local transforms,
    // so fingers, toes and other descendants inherit the mapped limb motion.
    for (int32 I = 0; I < ReferenceLocal.Num(); ++I)
    {
        const int32 Parent = Parents[I];
        const FTransform ParentComponent = Parent == INDEX_NONE
            ? FTransform::Identity : ComponentPose[Parent];
        FTransform Local = ReferenceLocal[I];
        if (const FCalibratedBinding* Mapping = MappedBones.Find(I))
        {
            const auto* Body = Mapping->Body.Get();
            const FTransform BoneWorld(
                (Body->GetComponentQuat() * Mapping->LocalRotation).GetNormalized(),
                Body->GetComponentTransform().TransformPosition(Mapping->LocalAnchor),
                FVector::OneVector);
            const FTransform DesiredComponent = BoneWorld.GetRelativeTransform(MeshToWorld);
            Local = DesiredComponent.GetRelativeTransform(ParentComponent);
        }
        Mesh->BoneSpaceTransforms[I] = Local;
        ComponentPose[I] = Local * ParentComponent;
    }
    Mesh->MarkRefreshTransformDirty();
    Mesh->RefreshBoneTransforms(nullptr);
}
