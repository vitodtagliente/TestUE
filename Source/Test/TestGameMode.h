#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"

#include "TestGameMode.generated.h"

class AActor;
class AController;

UCLASS()
class ATestGameMode : public AGameModeBase
{
    GENERATED_BODY()

protected:
    /** Called when a player joins to find the best spawn point */
    virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
};