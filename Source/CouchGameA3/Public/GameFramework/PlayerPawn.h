// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Shootable.h"
#include "GameFramework/Pawn.h"
#include "..\Data\PlayerVariablesPrimaryDataAsset.h"
#include "Components/SplineComponent.h"
#include "../Rails/RailSection.h"
#include "PlayerPawn.generated.h"

#define SHOW_PAWN_ERRORS true
#define SHOW_PAWN_WARNINGS false
#define SHOW_PAWN_DIES false
#define SHOW_PAWN_SETUP_POINT false
#define SHOW_PAWN_JUMPS false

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
	Dead
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInvicibilityChange, bool, bNewState);

UCLASS()
class COUCHGAMEA3_API APlayerPawn : public APawn, public IShootable
{
	GENERATED_BODY()

public:

	// ---------- DELEGATES ---------- \\
	
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnInvicibilityChange OnInvicibilityChange;
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category="Events")
	void CEOnJump();
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category="Events")
	void CEOnSideJump();
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category="Events")
	void CEOnLand();
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category="Events")
	void CEOnStartAccelerate();
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category="Events")
	void CEOnStopAccelerate();
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category="Events")
	void CEOnStartDecelerate();
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category="Events")
	void CEOnStopDecelerate();
	
	UPROPERTY(BlueprintReadWrite)
	bool bWasAccelerating = false;
	UPROPERTY(BlueprintReadWrite)
	bool bHasTriggeredAcceleration = false;
	UPROPERTY(BlueprintReadWrite)
	bool bWasDecelerating = false;
	UPROPERTY(BlueprintReadWrite)
	bool bHasTriggeredDeceleration = false;
	
	// ---------- VARIABLES ---------- \\
	
	// ----- WaterLily ----- \\
	
	// ----- Pitch
	
	UPROPERTY(BlueprintReadWrite, Category="WaterLily|Pitch")
	bool bIsElevatingWaterLily;
	UPROPERTY(BlueprintReadWrite, Category="WaterLily|Pitch")
	bool bIsLoweringWaterLily;
	
	UPROPERTY(BlueprintReadWrite, Category="WaterLily|Pitch")
	float WaterLilyCurrentPitchSpeed;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="WaterLily|Pitch")
	float WaterLilyPitchAcceleration;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="WaterLily|Pitch")
	float WaterLilyTargetPitch;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="WaterLily|Pitch")
	float WaterLilyReturningSpeed;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="WaterLily|Pitch")
	float WaterLilyMinPitch;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="WaterLily|Pitch")
	float WaterLilyMaxPitch;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="WaterLily|Pitch")
	float WaterLilyPitchError;
	
	// ----- Roll
	
	UPROPERTY(BlueprintReadWrite, Category="WaterLily|Roll")
	float TargetRoll = 0.0f;
	UPROPERTY(BlueprintReadWrite, Category="WaterLily|Roll")
	float JumpStartRoll = 30.0f;
	
	// ----- Timers ----- \\
	
	UPROPERTY(BlueprintReadWrite)
	FTimerHandle ResetTimerHandle;
	UPROPERTY(BlueprintReadWrite)
	FTimerHandle RespawnTimerHandle;
	UPROPERTY(BlueprintReadWrite)
	FTimerHandle FinishRespawnTimerHandle;
	
	// ----- Physics ----- \\
	
	// Used to trigger effects
	UPROPERTY(BlueprintReadWrite)
	float SpeedBeforeAcceleration;
	
	UPROPERTY(BlueprintReadWrite)
	float CurrentSpeed;
	UPROPERTY(BlueprintReadWrite)
	float OutOfZoneSpeed;
	UPROPERTY(BlueprintReadWrite)
	float SpeedBeforeCollision;
	UPROPERTY(BlueprintReadWrite)
	float CurrentPhaseSpeed;
	const float DISTANCE_SPLINE_ERROR = UE_KINDA_SMALL_NUMBER;
	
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
	TObjectPtr<URailSectionSubsystem> RailSubsystem;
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
	
	UPROPERTY(BlueprintReadWrite)
	TArray<TObjectPtr<APlayerPawn>> ThisTickCollisions;
	UPROPERTY(BlueprintReadWrite)
	TArray<TObjectPtr<APlayerPawn>> ThisSideJumpCollisions;
	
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
	FVector2D CurrentInput;
	
	UPROPERTY(BlueprintReadWrite)
	int CurrentGamePhase;
	
	// ----- Floating
	
	UPROPERTY(BlueprintReadWrite)
	float CurrentTimeOverModule;
	UPROPERTY(BlueprintReadWrite)
	bool bIsFloating = false;
	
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
	UPROPERTY(BlueprintReadWrite)
	float JumpYTarget;
	
	// ----- Others ----- \\
	
	UPROPERTY(BlueprintReadOnly)
	int32 PlayerId;
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	bool bIsIntangible;
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FVector FootsPositionOffset;
	UPROPERTY(BlueprintReadWrite)
	bool bIsRespawning;
	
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
	
	// ----- WaterLily ----- \\
	
	UFUNCTION(BlueprintCallable)
	virtual float ComputeWaterLilyPitch(float DeltaTime, float CurrentPitch);
	
	// ----- Physics ----- \\
	
	UFUNCTION(BlueprintCallable)
	virtual void HandlePhysicNormalMovement(float DeltaTime);
	UFUNCTION(BlueprintCallable)
	virtual void SetPhaseSpeed(int32 Phase);
	UFUNCTION(BlueprintCallable)
	virtual void ApplySpeed(float DeltaTime, float Speed);
	UFUNCTION(BlueprintCallable)
	virtual void CheckIfEndSpline();
	
	UFUNCTION(BlueprintCallable)
	virtual void ApplyBaseForces(float DeltaTime);
	UFUNCTION(BlueprintCallable)
	virtual void ApplyDampening(float DeltaTime);
	UFUNCTION(BlueprintCallable)
	virtual void ApplyAcceleration(float DeltaTime);
	UFUNCTION(BlueprintCallable)
	virtual void ApplyDeceleration(float DeltaTime);

	/**
	 * If player is out of game zone, modified its speed
	 * @return Is player out of game zone
	 */
	UFUNCTION(BlueprintCallable)
	virtual bool ComputeGameZone(float DeltaTime);
	
	UFUNCTION(BlueprintCallable)
	virtual bool IsTooFarForward();
	UFUNCTION(BlueprintCallable)
	virtual bool IsTooFarBackward();
	
	// ----- Handle collisions ----- \\
	
	UFUNCTION(BlueprintCallable)
	virtual void OnCollisionWithPlayer(APlayerPawn* OtherPlayer);
	UFUNCTION(BlueprintCallable)
	virtual bool CanCollideWithPlayer(APlayerPawn* OtherPlayer);
	UFUNCTION(BlueprintCallable)
	virtual void CollidedWithPlayer(APlayerPawn* OtherPlayer);
	UFUNCTION(BlueprintCallable)
	virtual void HandleVerticalCollision(APlayerPawn* OtherPlayer);
	UFUNCTION(BlueprintCallable)
	virtual void HandleSideJumpCollision(APlayerPawn* OtherPlayer);
	
	UFUNCTION(BlueprintCallable)
	virtual void TriggerCollisionEffect(APlayerPawn* OtherPlayer);
	
	UFUNCTION(BlueprintCallable)
	virtual bool CanCollideSideJumpWithPlayer(APlayerPawn* OtherPlayer);
	UFUNCTION(BlueprintCallable)
	virtual void RegisterCollideSideJumpWithPlayer(APlayerPawn* OtherPlayer);
	UFUNCTION(BlueprintCallable)
	virtual void ClearJumpRegister();
	UFUNCTION(BlueprintCallable)
	virtual void RemoveFromRegister(APlayerPawn* OtherPlayer);
	
	// ----- Setup ----- \\
	
	UFUNCTION(BlueprintCallable)
	virtual void GetSubsystems();
	UFUNCTION(BlueprintCallable)
	virtual void SetBaseVariables();
	UFUNCTION(BlueprintCallable)
	virtual URailSectionSubsystem* EnsureRailSubsystem();
	
	// ----- Inputs ----- \\
	
	UFUNCTION(BlueprintCallable)
	virtual void InputDirectionUpdate(float horizontalInput, float verticalInput);
	UFUNCTION(BlueprintCallable)
	virtual bool JumpInput();
	
	// ----- States ----- \\
	
	// ----- Tick
	
	UFUNCTION(BlueprintCallable)
	virtual void HandleJump(float DeltaTime);
	UFUNCTION(BlueprintCallable)
	virtual void HandleSideJump(float DeltaTime);
	UFUNCTION(BlueprintCallable)
	virtual void FloatingMovement(float DeltaTime);
	UFUNCTION(BlueprintCallable)
	virtual void HandleDead(float DeltaTime);
	
	// ----- Base Movements
	
	virtual bool TryGetPointPointers(FRailModulePoint* RailPoint, ERailNodeConnection Direction);
	virtual void SetupRailPoints(FRailModulePoint* RailPoint, ERailNodeConnection Direction);
	
	// ----- Jump
	
	UFUNCTION(BlueprintCallable)
	virtual bool CanForwardJump();
	UFUNCTION(BlueprintCallable)
	virtual bool CanSideJump(ERailNodeConnection jumpDirection, bool forcedMovement);
	static bool CanSideJumpOnPoint(FRailModulePoint& Point, ERailNodeConnection Direction, float& EndJumpY);
	UFUNCTION(BlueprintCallable)
	virtual void InitSideJump();
	
	// ----- Respawn
	
	UFUNCTION(BlueprintCallable)
	virtual void RespawnPlayer();
	UFUNCTION(BlueprintCallable)
	virtual void RespawnMovements(float DeltaTime);
	UFUNCTION(BlueprintCallable)
	virtual void FinishRespawn();
	virtual bool CanPointBeUsedForRespawn(FRailModulePoint* Point);
	
	// ----- Other
	
	UFUNCTION(BlueprintCallable)
	virtual void Die(int32 NumModulesToSkip = 0);
	
	// ----- Others ----- \\
	
	UFUNCTION(BlueprintCallable)
	virtual void TimerIntangible();
	UFUNCTION(BlueprintCallable)
	virtual int32 GetPlayerId();
	UFUNCTION(BlueprintCallable)
	virtual void RailHit(USplineMeshComponent* Spline);
	UFUNCTION(BlueprintCallable)
	virtual void SetInvincibility(bool bInvincible, bool bStartTimer = false);
	
	// ----- Debug ----- \\
	
	UFUNCTION(BlueprintCallable)
	virtual void PrintCurrentSection();
};