#include "TestCubeCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TestCubeMovementComponent.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "UObject/ConstructorHelpers.h"

ATestCubeCharacter::ATestCubeCharacter()
{
    PrimaryActorTick.bCanEverTick = false;

    // Networking
    SetReplicates(true);
    // Replicates the actor's transform from server to all clients after
    // the server receives it via the ServerUpdateTransform RPC.
    SetReplicateMovement(true);

    // Root Collision
    CollisionBox = CreateDefaultSubobject<UBoxComponent>(TEXT("CollisionBox"));
    RootComponent = CollisionBox;
    CollisionBox->SetCollisionProfileName(TEXT("Pawn"));
    CollisionBox->SetBoxExtent(FVector(50.f, 50.f, 50.f));
    CollisionBox->SetMobility(EComponentMobility::Movable);
    // Pawns should not block each other
    CollisionBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);

    // Mesh Setup
    CubeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CubeMesh"));
    CubeMesh->SetupAttachment(CollisionBox);
    CubeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> MeshAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (MeshAsset.Succeeded())
    {
        CubeMesh->SetStaticMesh(MeshAsset.Object);
        CubeMesh->SetRelativeScale3D(FVector(1.f, 1.f, 1.f));
        CubeMesh->SetRelativeLocation(FVector(0.f, 0.f, -50.f)); // Center it if needed
    }

    // Rotation setup
    SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
    SpringArm->SetupAttachment(RootComponent);
    SpringArm->TargetArmLength = 300.f;
    SpringArm->bUsePawnControlRotation = true;

    // Camera setup
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(SpringArm);

    // Movement
    MovementComponent = CreateDefaultSubobject<UTestCubeMovementComponent>(TEXT("MovementComponent"));
    // Link the movement component to our collision box
    MovementComponent->Initialize(CollisionBox);
}

void ATestCubeCharacter::BeginPlay()
{
    Super::BeginPlay();

    if (APlayerController* const playerController = Cast<APlayerController>(GetController()))
    {
        if (ULocalPlayer* const LocalPlayer = playerController->GetLocalPlayer())
        {
            if (UEnhancedInputLocalPlayerSubsystem* const Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
            {
                if (DefaultMappingContext)
                {
                    Subsystem->AddMappingContext(DefaultMappingContext, 0);
                }
            }
        }

        playerController->SetInputMode(FInputModeGameOnly());
        playerController->bShowMouseCursor = false;
    }
}

void ATestCubeCharacter::SetupPlayerInputComponent(UInputComponent* const PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    if (UEnhancedInputComponent* const EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
    {
        EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ATestCubeCharacter::MoveInput);
        EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &ATestCubeCharacter::LookInput);
        EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &ATestCubeCharacter::LookInput);
    }
}

void ATestCubeCharacter::OnRep_ReplicatedMovement()
{
    // Skip the inherited logic if we are the one controlling this pawn
    if (IsLocallyControlled())
    {
        return;
    }
    
    // Otherwise, let the engine do its thing for everyone else
    Super::OnRep_ReplicatedMovement();
}

void ATestCubeCharacter::MoveInput(const FInputActionValue& Value)
{
    FVector2D Input = Value.Get<FVector2D>();
    MovementComponent->AddInputVector(GetActorForwardVector() * Input.Y);
    MovementComponent->AddInputVector(GetActorRightVector() * Input.X);
}

void ATestCubeCharacter::LookInput(const FInputActionValue& Value)
{
    FVector2D LookAxis = Value.Get<FVector2D>();
    AddControllerYawInput(LookAxis.X * MouseSensitivity);
    AddControllerPitchInput(LookAxis.Y * MouseSensitivity);
}