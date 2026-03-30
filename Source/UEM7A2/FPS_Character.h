// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Camera/CameraShakeBase.h"
#include "FPS_Character.generated.h"

class UCameraComponent;
class UInputMappingContext;
class UInputAction;
struct FInputActionValue;

UCLASS()
class UEM7A2_API AFPS_Character : public ACharacter
{
	GENERATED_BODY()

public:
	AFPS_Character();

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void Tick(float DeltaTime) override;
	virtual void Landed(const FHitResult& Hit) override;

	// Input handlers
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void StartSprint();
	void StopSprint();
	void StartCrouch();
	void StopCrouch();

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
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> SprintAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> CrouchAction;

	// ---- Movement tuning ----

	UPROPERTY(EditDefaultsOnly, Category = "Movement", meta = (ClampMin = "100"))
	float WalkSpeed = 600.f;

	UPROPERTY(EditDefaultsOnly, Category = "Movement", meta = (ClampMin = "100"))
	float SprintSpeed = 1100.f;

	// ---- Camera / FOV ----

	UPROPERTY(EditDefaultsOnly, Category = "Camera", meta = (ClampMin = "60", ClampMax = "170"))
	float BaseFOV = 90.f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera", meta = (ClampMin = "60", ClampMax = "170"))
	float SprintFOV = 105.f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera", meta = (ClampMin = "1"))
	float FOVInterpSpeed = 8.f;

	// Optional landing camera shake — assign a shake asset in the editor to enable
	UPROPERTY(EditDefaultsOnly, Category = "Camera")
	TSubclassOf<UCameraShakeBase> LandingShake;

private:
	bool bIsSprinting = false;
};
