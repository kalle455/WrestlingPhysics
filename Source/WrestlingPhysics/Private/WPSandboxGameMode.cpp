// EXPERIMENTAL: test in a new empty level, not the default level with floor.
#include "WPSandboxGameMode.h"
#include "WPPhysicsFighter.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

AWPSandboxGameMode::AWPSandboxGameMode()
{
    DefaultPawnClass=nullptr;
}
void AWPSandboxGameMode::StartPlay()
{
    Super::StartPlay();
    auto* World=GetWorld();
    if (!World) return;
    auto* Floor=World->SpawnActor<AStaticMeshActor>(FVector(0,0,-25), FRotator::ZeroRotator);
    if (Floor)
    {
        auto* Mesh=Floor->GetStaticMeshComponent();
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
        Mesh->SetWorldScale3D(FVector(18,18,.5f));
        Mesh->SetCollisionProfileName(TEXT("BlockAll"));
        Mesh->SetCollisionObjectType(ECC_WorldStatic);
        Mesh->SetMobility(EComponentMobility::Static);
    }
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    // Give the optional straight-line walking test a clear runway on the existing floor.
    const bool bStrideTest=FParse::Param(FCommandLine::Get(),TEXT("WPStride"));
    auto* Player=World->SpawnActor<AWPPhysicsFighter>(FVector(bStrideTest?-800:-90,0,2), FRotator::ZeroRotator, Params);
    if (!bStrideTest)
        World->SpawnActor<AWPPhysicsFighter>(FVector(90,0,2), FRotator(0,180,0), Params);
    if (auto* PC=World->GetFirstPlayerController())
        if (Player) PC->Possess(Player);
    DrawDebugBox(World,FVector(0,0,1),FVector(850,850,1),FColor::White,true);
}
