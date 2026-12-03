// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Shootable.h"
#include "GameFramework/Pawn.h"
#include "..\Data\PlayerVariablesPrimaryDataAsset.h"
#include "Components/SplineComponent.h"
#include "../Rails/RailSection.h"
#include "PlayerPawn.generated.h"

class UEffectSubsystem;
class URailSectionSubsystem;
class UPlayerVariablesPrimaryDataAsset;
struct FRailModulePoint;

UENUM(BlueprintType)
enum class EPlayerState : uint8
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

	// ---------- VARIABLES ---------- \\
	
	// ----- Timers ----- \\
	
	UPROPERTY(BlueprintReadWrite)
	FTimerHandle ResetTimerHandle;
	UPROPERTY(BlueprintReadWrite)
	FTimerHandle RespawnTimerHandle;
	UPROPERTY(BlueprintReadWrite)
	FTimerHandle FinishRespawnTimerHandle;
	
	// ----- Rails ----- \\
	
	// ----- Points

	TObjectPtr<FRailModulePoint> CurrentRailStartPoint;
	TObjectPtr<FRailModulePoint> CurrentRailEndPoint;
	TObjectPtr<FRailModulePoint> RespawnTargetRailPoint;
	
	// ----- Splines
	
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<USplineComponent> CurrentRailSpline;
	
	// ----- Other
	
	// ----- Objects ----- \\
	
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<URailSectionSubsystem> CachedRailSubsystem;
	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<UEffectSubsystem> EffectSubsystem;
	
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<APC_ShootRail> PC;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<UPlayerVariablesPrimaryDataAsset> PlayerSettings;
	
	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<AGameCameraPawn> Camera;
	
	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<UCurveFloat> JumpCurve;
	
	// ----- Movements ----- \\
	
	UPROPERTY(BlueprintReadWrite)
	TArray<ERailNodeConnection> Priorities {
		ERailNodeConnection::Front,
		ERailNodeConnection::HalfForward,
		ERailNodeConnection::SmallForward,
		ERailNodeConnection::Right,
		ERailNodeConnection::Left
	};
	
	UPROPERTY(BlueprintReadWrite)
	EPlayerState CurrentPlayerState = EPlayerState::Normal;
	UPROPERTY(BlueprintReadWrite)
	ERailNodeConnection ChoosenDirection;
	UPROPERTY(BlueprintReadWrite)
	ERailNodeConnection CurrentDirection;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector PosOffset = FVector::ZeroVector;
	UPROPERTY(BlueprintReadWrite)
	FVector2D InputDirection;
	
	UPROPERTY(BlueprintReadWrite)
	float SplineAdvencementThisTick;
	
	UPROPERTY(BlueprintReadWrite)
	int currentGamePhase;
	
	// ----- Jump
	
	UPROPERTY(BlueprintReadWrite)
	ERailNodeConnection CurrentJumpDirection;
	
	UPROPERTY(BlueprintReadWrite)
	FVector SideJumpStart;
	UPROPERTY(BlueprintReadWrite)
	FVector SideJumpEnd;
	
	UPROPERTY(BlueprintReadWrite)
	float SideJumpAlpha;
	UPROPERTY(BlueprintReadWrite)
	float StartHeight;
	UPROPERTY(BlueprintReadWrite)
	float CurrentJumpTimer;
	
	UPROPERTY(BlueprintReadWrite)
	bool canJump;
	
	// ----- Others ----- \\
	
	UPROPERTY(BlueprintReadOnly)
	int32 PlayerId;
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	bool bIsIntangible;
	
	// TO REMOVE \\
	
	UPROPERTY()
	TArray<ERailNodeConnection> LeftPriority;
	UPROPERTY()
	TArray<ERailNodeConnection> RightPriority;
	UPROPERTY()
	TArray<ERailNodeConnection> MiddlePriority;
	
	// ---------- FUNCTIONS ---------- \\
	
	// ----- Built-in ----- \\
	
public:
	APlayerPawn();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	// ----- Interfaces ----- \\
	
	// ----- Start IShootable
	
	virtual float GetScore_Implementation() override;
	virtual void BehaviorOnHit_Implementation(int32 PlayerLobbyId, bool& GiveScore, float& ScoreToGive) override;
	
	// ----- End IShootable
	
	// ----- Inputs ----- \\
	
	UFUNCTION(BlueprintCallable)
	virtual void InputDirectionUpdate(float horizontalInput, float verticalInput);
	UFUNCTION(BlueprintCallable)
	virtual float JumpInput();
	
	// ----- States ----- \\
	
	// ----- Base Movements
	
	virtual void SetupRailPoints(FRailModulePoint* RailPoint, ERailNodeConnection Direction);
	UFUNCTION(BlueprintCallable)
	virtual float ComputeSpeedBoundsMultiplier();
	
	// ----- Jump
	
	UFUNCTION(BlueprintCallable)
	virtual bool CanForwardJump();
	UFUNCTION(BlueprintCallable)
	virtual bool CanSideJump(ERailNodeConnection jumpDirection, bool forcedMovement);
	UFUNCTION(BlueprintCallable)
	virtual void HandleJump(float DeltaTime);
	static bool CanSideJumpOnPoint(FRailModulePoint& Point, ERailNodeConnection Direction);
	
	// ----- Respawn
	
	UFUNCTION(BlueprintCallable)
	virtual void RespawnPlayer();
	UFUNCTION(BlueprintCallable)
	virtual void FindRespawnPoint();
	UFUNCTION(BlueprintCallable)
	virtual void RespawnMovements(float DeltaTime);
	UFUNCTION(BlueprintCallable)
	virtual void FinishRespawn();
	
	// ----- Other
	
	UFUNCTION(BlueprintCallable)
	virtual void Die();
	
	// ----- Others ----- \\
	
	UFUNCTION(BlueprintCallable)
	virtual void TimerIntangible();
	UFUNCTION(BlueprintCallable)
	virtual int32 GetPlayerId();
	UFUNCTION(BlueprintCallable)
	virtual void RailHit();
};