#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"

#include "TestCubeMovementComponent.generated.h"

class UBoxComponent;

/**
 * Custom movement component for ATestCubeCharacter.
 *
 * Responsibilities:
 *   - Horizontal movement with acceleration / deceleration
 *   - Gravity and basic ground detection
 *   - Sweep-based collision with wall sliding
 *   - Actor rotation to match controller yaw
 *   - Multiplayer: owning client sends its transform to the server via an
 *     unreliable RPC; the server sets the authoritative position and
 *     SetReplicateMovement broadcasts it to all other clients automatically.
 *
 * Usage:
 *   1. Create the component on the owning Pawn.
 *   2. Call Initialize(CollisionBox) in the Pawn constructor.
 *   3. Call AddInputVector() from the Pawn's input handlers each frame.
 */
UCLASS()
class UTestCubeMovementComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    // Constructor
    UTestCubeMovementComponent();

    // Tick function for movement logic; called every frame by the owning actor.
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    // Bind the component to the box that will be swept through the world.
    void Initialize(UBoxComponent* InBox);
    // Accumulate a world-space movement direction for this frame.
    void AddInputVector(const FVector& WorldDirection);

protected:
    // Units/s² — rate of speed build-up while input is held.
    UPROPERTY(EditAnywhere, Category="Movement")
    float Acceleration = 1200.f;
    // Fraction of Acceleration/Deceleration applied while airborne.
    // 0 = no air control, 1 = full ground-level control in the air.
    UPROPERTY(EditAnywhere, Category="Movement", meta=(ClampMin="0.0", ClampMax="1.0"))
    float AirControl = 0.3f;
    // Units/s² — rate of speed bleed-off when input is released.
    UPROPERTY(EditAnywhere, Category="Movement")
    float Deceleration = 800.f;
    // Units/s² — downward acceleration while airborne.
    UPROPERTY(EditAnywhere, Category="Movement")
    float Gravity = 980.f;
    // Units/s — maximum downward speed (terminal velocity).
    UPROPERTY(EditAnywhere, Category="Movement")
    float MaxFallSpeed = 2000.f;
    // Units/s — top horizontal speed.
    UPROPERTY(EditAnywhere, Category="Movement")
    float MoveSpeed = 600.f;

private:
    // Internal tick steps (called in order each frame)
    void CheckGrounded();
    void ApplyGravity(float DeltaTime);
    void FilterInput();
    void CalcVelocity(float DeltaTime);
    void PerformMovement(float DeltaTime);

    // Server RPC — called every frame by the owning client to push its locally
    // simulated transform to the server.  The server applies it authoritatively;
    // SetReplicateMovement then propagates the result to all other clients.
    //
    // Unreliable is intentional: a dropped packet is irrelevant because the
    // next frame sends a fresh update.
    UFUNCTION(Server, Unreliable)
    void ServerUpdateTransform(const FVector_NetQuantize& NewLocation, const FRotator& NewRotation);

    // The box component that is swept through the world.
    UPROPERTY()
    TObjectPtr<UBoxComponent> BoxComponent;

    // State variables for the current frame's movement calculation. Not replicated;
    FVector HorizontalVelocity = FVector::ZeroVector;
    FVector PendingInput       = FVector::ZeroVector;
    FVector CurrentInput       = FVector::ZeroVector;
    float   VerticalVelocity   = 0.f;
    bool    bIsGrounded        = false;
};