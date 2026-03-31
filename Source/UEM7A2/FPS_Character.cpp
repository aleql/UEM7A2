// Copyright Epic Games, Inc. All Rights Reserved.

#include "FPS_Character.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputActionValue.h"

AFPS_Character::AFPS_Character()
{
	PrimaryActorTick.bCanEverTick = true;

	// ---- Camera ----
	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
	FirstPersonCamera->SetRelativeLocation(FVector(0.f, 0.f, 70.f));
	FirstPersonCamera->bUsePawnControlRotation = true;
	FirstPersonCamera->FieldOfView = BaseFOV;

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

	// ---- Movement ----
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->MaxWalkSpeed          = WalkSpeed;
	Movement->MaxWalkSpeedCrouched  = 300.f;
	Movement->JumpZVelocity         = 500.f;
	Movement->AirControl            = 0.2f;
	Movement->bOrientRotationToMovement = false;
	Movement->GetNavAgentPropertiesRef().bCanCrouch = true;

	// Controller yaw drives character facing; pitch stays on camera only
	bUseControllerRotationYaw   = true;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll  = false;
}

void AFPS_Character::BeginPlay()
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

void AFPS_Character::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EIC)
	{
		return;
	}

	if (MoveAction)
	{
		EIC->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AFPS_Character::Move);
	}
	if (LookAction)
	{
		EIC->BindAction(LookAction, ETriggerEvent::Triggered, this, &AFPS_Character::Look);
	}
	if (JumpAction)
	{
		EIC->BindAction(JumpAction, ETriggerEvent::Started,   this, &ACharacter::Jump);
		EIC->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	}
	if (SprintAction)
	{
		EIC->BindAction(SprintAction, ETriggerEvent::Started,   this, &AFPS_Character::StartSprint);
		EIC->BindAction(SprintAction, ETriggerEvent::Completed, this, &AFPS_Character::StopSprint);
	}
	if (CrouchAction)
	{
		EIC->BindAction(CrouchAction, ETriggerEvent::Started,   this, &AFPS_Character::StartCrouch);
		EIC->BindAction(CrouchAction, ETriggerEvent::Completed, this, &AFPS_Character::StopCrouch);
	}
}

void AFPS_Character::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const float TargetFOV = bIsSprinting ? SprintFOV : BaseFOV;
	FirstPersonCamera->FieldOfView = FMath::FInterpTo(
		FirstPersonCamera->FieldOfView, TargetFOV, DeltaTime, FOVInterpSpeed);
}

void AFPS_Character::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);

	if (LandingShake)
	{
		UE_LOG(LogTemp, Warning, TEXT("Landed triggered"));
		if (APlayerController* PC = Cast<APlayerController>(GetController()))
		{
			PC->ClientStartCameraShake(LandingShake);
		}
	}
}

// ---- Input handlers ----

void AFPS_Character::Move(const FInputActionValue& Value)
{
	const FVector2D Axes = Value.Get<FVector2D>();
	if (!Controller || Axes.IsNearlyZero())
	{
		return;
	}

	const FRotator YawRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);
	const FVector ForwardDir = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector RightDir   = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	AddMovementInput(ForwardDir, Axes.Y); // W/S → X axis of the action
	AddMovementInput(RightDir,   Axes.X); // A/D → Y axis of the action
}

void AFPS_Character::Look(const FInputActionValue& Value)
{
	const FVector2D Axes = Value.Get<FVector2D>();
	AddControllerYawInput(Axes.X);
	AddControllerPitchInput(Axes.Y);
}

void AFPS_Character::StartSprint()
{
	bIsSprinting = true;
	GetCharacterMovement()->MaxWalkSpeed = SprintSpeed;
}

void AFPS_Character::StopSprint()
{
	bIsSprinting = false;
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

void AFPS_Character::StartCrouch()
{
	Crouch();
}

void AFPS_Character::StopCrouch()
{
	UnCrouch();
}
