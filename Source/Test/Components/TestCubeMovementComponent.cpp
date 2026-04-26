#include "TestCubeMovementComponent.h"

#include "Components/BoxComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"

UTestCubeMovementComponent::UTestCubeMovementComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    SetIsReplicatedByDefault(true);
}

void UTestCubeMovementComponent::Initialize(UBoxComponent* const InBox)
{
    BoxComponent = InBox;
}

void UTestCubeMovementComponent::AddInputVector(const FVector& WorldDirection)
{
    PendingInput += WorldDirection;
}

void UTestCubeMovementComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* const ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    AActor* const Owner = GetOwner();
    if (!Owner || !BoxComponent)
    {
        return;
    }

    // Only the locally controlled pawn simulates movement.
    // Remote pawns receive their position through actor replication.
    APawn* const OwnerPawn = Cast<APawn>(Owner);
    if (OwnerPawn && !OwnerPawn->IsLocallyControlled())
    {
        return;
    }

    CheckGrounded();
    ApplyGravity(DeltaTime);
    FilterInput();
    CalcVelocity(DeltaTime);
    PerformMovement(DeltaTime);

    // The character movement is purely client authoritative, 
    // so the server and remote clients get their position through replication. 
    // The owning client pushes its locally simulated transform to the server every frame via ServerUpdateTransform().

    // Rotate actor to match the controller yaw so forward always faces the camera.
    if (AController* const Controller = OwnerPawn ? OwnerPawn->GetController() : nullptr)
    {
        Owner->SetActorRotation(FRotator(0.f, Controller->GetControlRotation().Yaw, 0.f));
    }

    // Clients push their locally simulated transform to the server every frame.
    // HasAuthority() is true on the listen-server host so no RPC is needed there.
    if (OwnerPawn && !OwnerPawn->HasAuthority())
    {
        ServerUpdateTransform(Owner->GetActorLocation(), Owner->GetActorRotation());
    }
}

void UTestCubeMovementComponent::CheckGrounded()
{
    const float HalfHeight = BoxComponent->GetScaledBoxExtent().Z;

    // Start from the TOP of the box so the trace never begins inside floor
    // geometry (which would cause it to miss and falsely report airborne).
    const FVector TraceStart = BoxComponent->GetComponentLocation() + FVector(0.f, 0.f, HalfHeight);
    const FVector TraceEnd   = TraceStart - FVector(0.f, 0.f, HalfHeight * 2.f + 4.f);

    FCollisionQueryParams Params;
    Params.AddIgnoredActor(GetOwner());

    FHitResult Hit;
    bIsGrounded = GetWorld()->LineTraceSingleByChannel(
        Hit, TraceStart, TraceEnd, ECC_WorldStatic, Params
    );
}

void UTestCubeMovementComponent::ApplyGravity(const float DeltaTime)
{
    if (bIsGrounded)
    {
        VerticalVelocity = 0.f;
    }
    else
    {
        VerticalVelocity = FMath::Max(VerticalVelocity - Gravity * DeltaTime, -MaxFallSpeed);
    }
}

void UTestCubeMovementComponent::FilterInput()
{
    CurrentInput = PendingInput.GetClampedToMaxSize(1.f);
    PendingInput = FVector::ZeroVector;
}

void UTestCubeMovementComponent::CalcVelocity(const float DeltaTime)
{
    const FVector TargetVelocity = FVector(CurrentInput.X, CurrentInput.Y, 0.f) * MoveSpeed;
    const bool    bHasInput      = !TargetVelocity.IsNearlyZero();

    // Reduce responsiveness while airborne for a more natural feel.
    const float AccelRate = bIsGrounded ? Acceleration : Acceleration * AirControl;
    const float DecelRate = bIsGrounded ? Deceleration : Deceleration * AirControl;

    HorizontalVelocity = FMath::VInterpConstantTo(
        HorizontalVelocity, TargetVelocity, DeltaTime, bHasInput ? AccelRate : DecelRate
    );
}

void UTestCubeMovementComponent::PerformMovement(const float DeltaTime)
{
    const FVector MoveDelta = (HorizontalVelocity + FVector(0.f, 0.f, VerticalVelocity)) * DeltaTime;
    const FQuat   Quat      = BoxComponent->GetComponentQuat();

    FHitResult Hit;
    BoxComponent->MoveComponent(MoveDelta, Quat, true, &Hit);

    if (Hit.IsValidBlockingHit())
    {
        // Project the remaining movement onto the blocking surface and continue.
        const FVector SlideDelta =
            FVector::VectorPlaneProject(MoveDelta * (1.f - Hit.Time), Hit.Normal);
        BoxComponent->MoveComponent(SlideDelta, Quat, true);

        // Remove the velocity component pointing into the wall.
        HorizontalVelocity = FVector::VectorPlaneProject(HorizontalVelocity, Hit.Normal);
    }
}

void UTestCubeMovementComponent::ServerUpdateTransform_Implementation(const FVector_NetQuantize& NewLocation, const FRotator& NewRotation)
{
    AActor* const Owner = GetOwner();
    if (!Owner)
    {
        return;
    }

    // Set the authoritative position on the server. SetReplicateMovement then
    // broadcasts the result to all other clients automatically.
    Owner->SetActorLocationAndRotation(NewLocation, NewRotation);
}