// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Camera/CameraShakeBase.h"
#include "Tank_Character.generated.h"

class UCameraComponent;
class UInputMappingContext;
class UInputAction;
struct FInputActionValue;

UCLASS()
class UEM7A2_API ATank_Character : public ACharacter
{
	GENERATED_BODY()

public:
	ATank_Character();

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void Tick(float DeltaTime) override;

	// Tank input handlers
	void Move(const FInputActionValue& Value);

	// Stop Moving
	void StopMove(const FInputActionValue& Value);

	// ---- Components ----

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	UCameraComponent* FirstPersonCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mesh")
	UStaticMeshComponent* CubeMesh;

	// ---- Input assets (assign in editor on the BP/CDO) ----

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> JumpAction;

	// ---- Movement tuning ----

	UPROPERTY(EditDefaultsOnly, Category = "Movement", meta = (ClampMin = "100"))
	float TankMoveSpeed = 400.f;

	UPROPERTY(EditDefaultsOnly, Category = "Movement", meta = (ClampMin = "10", ClampMax = "360"))
	float TankRotationSpeed = 90.f;

	UPROPERTY(EditDefaultsOnly, Category = "Movement", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float ReverseSpeedMultiplier = 0.6f;

	// ---- Camera Shake ----

	// Camera shake played while moving (assign a shake asset in editor to enable)
	UPROPERTY(EditDefaultsOnly, Category = "Camera")
	TSubclassOf<UCameraShakeBase> MovementShake;

	// Minimum speed to trigger movement shake (prevents shake when barely moving)
	UPROPERTY(EditDefaultsOnly, Category = "Camera", meta = (ClampMin = "0"))
	float MovementShakeSpeedThreshold = 50.f;

private:
	float CurrentRotationInput = 0.f;
	bool bIsShakePlaying = false;
};
