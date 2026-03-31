// Copyright Epic Games, Inc. All Rights Reserved.

#include "Tank_Character.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputActionValue.h"

ATank_Character::ATank_Character()
{
	PrimaryActorTick.bCanEverTick = true;

	// ---- First-Person Camera ----
	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
	FirstPersonCamera->SetRelativeLocation(FVector(0.f, 0.f, 70.f));
	FirstPersonCamera->bUsePawnControlRotation = false;  // Camera locked to character body
	FirstPersonCamera->FieldOfView = 90.f;

	// ---- Cube mesh ----
	CubeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CubeMesh"));
	CubeMesh->SetupAttachment(GetCapsuleComponent());
	CubeMesh->SetRelativeScale3D(FVector(0.7f, 0.7f, 1.8f));
	CubeMesh->SetRelativeLocation(FVector(0.f, 0.f, -90.f));
	CubeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(
		TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeAsset.Succeeded())
	{
		CubeMesh->SetStaticMesh(CubeAsset.Object);
	}

	// ---- Movement Configuration ----
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->MaxWalkSpeed          = TankMoveSpeed;
	Movement->JumpZVelocity         = 500.f;
	Movement->AirControl            = 0.2f;

	// Disable automatic rotation to movement direction
	Movement->bOrientRotationToMovement = false;
	Movement->RotationRate = FRotator(0.f, 0.f, 0.f);  // Manual rotation only

	// Character rotation settings - no controller-driven rotation
	bUseControllerRotationYaw   = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll  = false;
}

void ATank_Character::BeginPlay()
{
	Super::BeginPlay();

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			if (DefaultMappingContext)
			{
				Subsystem->AddMappingContext(DefaultMappingContext, 0);
			}
		}
	}
}

void ATank_Character::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EIC)
	{
		return;
	}

	if (MoveAction)
	{
		EIC->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ATank_Character::Move);
		EIC->BindAction(MoveAction, ETriggerEvent::Completed, this, &ATank_Character::StopMove);
		EIC->BindAction(MoveAction, ETriggerEvent::Canceled, this, &ATank_Character::StopMove);
	}
	if (JumpAction)
	{
		EIC->BindAction(JumpAction, ETriggerEvent::Started,   this, &ACharacter::Jump);
		EIC->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	}
}

void ATank_Character::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Apply rotation based on A/D input (stored in CurrentRotationInput)
	if (!FMath::IsNearlyZero(CurrentRotationInput))
	{
		// Calculate rotation amount for this frame
		float RotationThisFrame = CurrentRotationInput * TankRotationSpeed * DeltaTime;

		// Apply yaw rotation to character
		FRotator NewRotation = GetActorRotation();
		NewRotation.Yaw += RotationThisFrame;
		SetActorRotation(NewRotation);
	}

	// ---- Camera shake while moving ----
	if (MovementShake)
	{
		// Get current horizontal speed (ignore Z for jumping)
		FVector Velocity = GetVelocity();
		float Speed2D = FVector(Velocity.X, Velocity.Y, 0.f).Size();

		// Check if we're moving fast enough to trigger shake
		bool bShouldShake = Speed2D > MovementShakeSpeedThreshold;

		if (bShouldShake && !bIsShakePlaying)
		{
			// Start shake
			if (APlayerController* PC = Cast<APlayerController>(GetController()))
			{
				PC->ClientStartCameraShake(MovementShake);
				bIsShakePlaying = true;
			}
		}
		else if (!bShouldShake && bIsShakePlaying)
		{
			// Stop shake
			if (APlayerController* PC = Cast<APlayerController>(GetController()))
			{
				PC->ClientStopCameraShake(MovementShake);
				bIsShakePlaying = false;
			}
		}
	}
}

// ---- Input handler ----

void ATank_Character::Move(const FInputActionValue& Value)
{
	const FVector2D Axes = Value.Get<FVector2D>();

	// Forward/backward movement (W/S) - uses Axes.Y
	if (!FMath::IsNearlyZero(Axes.Y))
	{
		// Get character's current facing direction (not camera!)
		FVector ForwardDir = GetActorForwardVector();

		// Apply reverse speed penalty when moving backward
		float SpeedMultiplier = (Axes.Y < 0.f) ? ReverseSpeedMultiplier : 1.f;

		AddMovementInput(ForwardDir, Axes.Y * SpeedMultiplier);
	}

	// Rotation (A/D) - uses Axes.X
	// Store for Tick() to apply gradual rotation
	CurrentRotationInput = Axes.X;
}

void ATank_Character::StopMove(const FInputActionValue& Value)
{
	CurrentRotationInput = 0.f;
}
