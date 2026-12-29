#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "WPSandboxGameMode.generated.h"

UCLASS()
class WRESTLINGPHYSICS_API AWPSandboxGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AWPSandboxGameMode();
    virtual void StartPlay() override;
};
