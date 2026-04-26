#include "TestGameMode.h"

#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/PlayerState.h"

AActor* ATestGameMode::ChoosePlayerStart_Implementation(AController* const Player)
{
    TArray<AActor*> FoundStarts;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), APlayerStart::StaticClass(), FoundStarts);

    if (FoundStarts.Num() == 0) return Super::ChoosePlayerStart_Implementation(Player);

    // Get a unique index for this player
    // Note: PlayerState is assigned shortly after login
    int32 PlayerIndex = 0;

    if (Player && Player->PlayerState)
    {
        // Option A: Use the engine's internal ID (incremental)
        PlayerIndex = Player->GetPlayerState<APlayerState>()->GetPlayerId();
    }
    else
    {
        // Option B: Fallback to a simple counter if PlayerState isn't ready
        static int32 StaticCounter = 0;
        PlayerIndex = StaticCounter++;
    }

    // Use modulo to wrap around if there are more players than spawn points
    int32 SelectionIndex = PlayerIndex % FoundStarts.Num();

    return FoundStarts[SelectionIndex];
}