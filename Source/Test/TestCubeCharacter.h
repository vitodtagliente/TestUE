#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "InputActionValue.h"

#include "TestCubeCharacter.generated.h"

class UBoxComponent;
class UCameraComponent;
class UInputMappingContext;
class USpringArmComponent;
class UStaticMeshComponent;
class UTestCubeMovementComponent;
class UInputAction;

/*
 * A simple Pawn that represents a cube which can be moved around with input and replicated to other clients.
 */
UCLASS()
class ATestCubeCharacter : public APawn
{
    GENERATED_BODY()

public:
    ATestCubeCharacter();

protected:
    virtual void BeginPlay() override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
    virtual void OnRep_ReplicatedMovement() override;

private:
    // Input handlers
    void MoveInput(const FInputActionValue& Value);
    void LookInput(const FInputActionValue& Value);

    // Components    
    // The camera component
    UPROPERTY(VisibleAnywhere, Category="Components")
    TObjectPtr<UCameraComponent> Camera;
    // The collision box component
    UPROPERTY(VisibleAnywhere, Category="Components")
    TObjectPtr<UBoxComponent> CollisionBox;
    // The static mesh component for the cube
    UPROPERTY(VisibleAnywhere, Category="Components")
    TObjectPtr<UStaticMeshComponent> CubeMesh;
    // The spring arm component for the camera
    UPROPERTY(VisibleAnywhere, Category="Components")
    TObjectPtr<USpringArmComponent> SpringArm;
    // The movement component
    UPROPERTY(VisibleAnywhere, Category="Components")
    TObjectPtr<UTestCubeMovementComponent> MovementComponent;

    // Enhanced Input
    UPROPERTY(EditAnywhere, Category="Input")
    TObjectPtr<UInputMappingContext> DefaultMappingContext;
    UPROPERTY(EditAnywhere, Category="Input")
    class UInputAction* MoveAction;
    UPROPERTY(EditAnywhere, Category="Input")
    class UInputAction* LookAction;
    UPROPERTY(EditAnywhere, Category="Input")
    class UInputAction* MouseLookAction;

    // Settings
    UPROPERTY(EditAnywhere, Category="Movement")
    float MouseSensitivity = 1.5f;
};