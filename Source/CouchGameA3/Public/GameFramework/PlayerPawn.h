// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Shootable.h"
#include "GameFramework/Pawn.h"
#include "..\Data\PlayerVariablesPrimaryDataAsset.h"
#include "Components/SplineComponent.h"
#include "../Rails/RailSection.h"
#include "PlayerPawn.generated.h"

#define CHECK_PTR(Pointer) { \
	if (!Pointer) { \
		UE_LOG(LogTemp, Error, TEXT("%hs : %d : %s is null."), \
		__FILE__, __LINE__, TEXT(#Pointer)); \
		return; \
	} \
}
#define CHECK_PTR_UOBJECT(Pointer) { \
	if (!IsValid(Pointer)) { \
		UE_LOG(LogTemp, Error, TEXT("%hs : %d : %s is null."), \
		__FILE__, __LINE__, TEXT(#Pointer)); \
		return; \
	} \
}

class URailSectionSubsystem;
class UPlayerVariablesPrimaryDataAsset;
struct FRailModulePoint;

enum class EPlayerState
{
	None,
	Normal,
	NormalJumping,
	SideJumping,
	Dead,
	Respawning
};

UCLASS()
class COUCHGAMEA3_API APlayerPawn : public APawn, public IShootable
{
	GENERATED_BODY()

public:

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<USplineComponent> CurrentRailSpline;

	TObjectPtr<FRailModulePoint> CurrentRailStartPoint;
	TObjectPtr<FRailModulePoint> CurrentRailEndPoint;

	TObjectPtr<FRailModulePoint> RespawnTargetRailPoint;

	UPROPERTY()
	TObjectPtr<URailSectionSubsystem> CachedRailSubsystem;
	int32 PlayerId;
	UPROPERTY()
	TObjectPtr<APC_ShootRail> PC;
	
	UPROPERTY()
	TArray<ERailNodeConnection> LeftPriority;
	UPROPERTY()
	TArray<ERailNodeConnection> RightPriority;
	UPROPERTY()
	TArray<ERailNodeConnection> MiddlePriority;

	UPROPERTY(EditAnywhere)
	TObjectPtr<UPlayerVariablesPrimaryDataAsset> PlayerSettings;

	FVector2D InputDirection;
	ERailNodeConnection ChoosenDirection;
	ERailNodeConnection CurrentJumpDirection;

	EPlayerState PlayerState = EPlayerState::Normal;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	bool canJump;

	FVector SideJumpStart;
	FVector SideJumpEnd;
	float SideJumpAlpha;

	float SplineAdvencementThisTick;
	int currentGamePhase;

	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<AGameCameraPawn> Camera;
	UPROPERTY(EditAnywhere)
	FVector PosOffset = FVector::ZeroVector;
	
	FTimerHandle ResetTimerHandle;
	FTimerHandle RespawnTimerHandle;
	FTimerHandle FinishRespawnTimerHandle;
	
	// Sets default values for this pawn's properties
	APlayerPawn();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	
public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	UFUNCTION(BlueprintCallable)
	virtual void InputDirectionUpdate(float horizontalInput, float verticalInput);

	UFUNCTION(BlueprintCallable)
	virtual float TryJump();

	virtual bool NormalJump();

	virtual bool SideJump(ERailNodeConnection jumpDirection, bool forcedMovement);


	UFUNCTION(BlueprintCallable)
	virtual void Die();

	UFUNCTION(BlueprintCallable)
	void RespawnPlayer();
	UFUNCTION(BlueprintCallable)
	void FindRespawnPoint();
	UFUNCTION(BlueprintCallable)
	void RespawnMovements(float DeltaTime);
	UFUNCTION(BlueprintCallable)
	float ComputeSpeedBoundsMultiplier();
	UFUNCTION(BlueprintCallable)
	void FinishRespawn();
	
	virtual float GetScore_Implementation() override;
	
	virtual void BehaviorOnHit_Implementation(bool& GiveScore, float& ScoreToGive) override;

	virtual void SetupRailPoints(FRailModulePoint* RailPoint, ERailNodeConnection Direction);
	
	UFUNCTION(BlueprintCallable)
	void TimerIntangible();
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	bool bIsIntangible;
	
	virtual void HandleJump(float DeltaTime);
	ERailNodeConnection CurrentDirection;
	UFUNCTION(BlueprintCallable)
	virtual void RailHit();
	float StartHeight;
	UPROPERTY()
	TObjectPtr<UCurveFloat> JumpCurve;
	float CurrentJumpTimer;
};