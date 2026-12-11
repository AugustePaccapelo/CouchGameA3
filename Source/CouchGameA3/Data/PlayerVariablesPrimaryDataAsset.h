// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CouchGameA3/PC_ShootRail.h"
#include "Engine/DataAsset.h"
#include "PlayerVariablesPrimaryDataAsset.generated.h"

USTRUCT(BlueprintType)
struct FMovementParameter
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "boat and camera speed in each phase", ForceUnits="cm/s"))
	TArray<float> PhaseSpeeds;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Physics", meta=(ForceUnits="cm/s²"))
	float Dampening = 200.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Physics", meta=(ForceUnits="cm/s²"))
	float Acceleration = 50.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Physics", meta=(ForceUnits="cm/s²"))
	float Deceleration = 50.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Physics")
	float ForwardSpeedMultiplicator = 1.25f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Physics")
	float BackwardSpeedMultiplicator = 0.75f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Physics")
	float BounceCollisionCoefficient = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Physics", meta=(ForceUnits="cm/s"))
	float MinSpeedDifferential = 100.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Physics", meta=(ForceUnits="cm/s"))
	float MinDeathSpeedDifferential = 100.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Physics", meta=(ForceUnits="cm/s"))
	float MinSpeedTransfer = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Physics", meta=(ForceUnits="cm/s"))
	float MaxSpeedTransfer = 1000.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "side input minimum to get registered"))
	float MinInputSide = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "front/back input minimum to get registered"))
	float MinInputUpDown = 1.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Physics", meta=(ForceUnits="cm/s"))
	float SpeedChangeToTriggerAcceleration = 25.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Physics", meta=(ForceUnits="cm/s"))
	float SpeedChangeToTriggerDeceleration = 10.0f;
};

USTRUCT(BlueprintType)
struct FGameZoneParameters
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "minimum distance from cam"))
	float BoundMin = 500.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "maximum distance from cam"))
	float BoundMax = 1200.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float OutOfGameZoneSpeedMultiplicator = 2.25f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ForceUnits="cm/s²"))
	float OutOfGameZoneAcceleration = 2000.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ForceUnits="cm/s²"))
	float OutOfGameZoneDeceleration = 12000.0f;
};

USTRUCT(BlueprintType)
struct FJumpParameters
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "duration of the jump", ClampMin = "0.01", ForceUnits="s"))
	float JumpDuration = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta =(ForceUnits="cm"))
	float MaxJumpHeight = 100.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<UCurveFloat> JumpCurve;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta =(ForceUnits="cm", ToolTip="Distance offset allowed to get back up on rails"))
	float JumpDistanceError = 20.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ForceUnits="cm", ToolTip="Kill player at - this height from start height"))
	float JumpHeightDeath = 50.0f;
};

USTRUCT(BlueprintType)
struct FRespawnParameters
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "invincibility time on respawn", ClampMin = "0", ForceUnits="s"), Category = "Respawn")
	float RespawnInvincibilityTime = 2.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ForceUnits="seconds", ToolTip="Time before respawning players after a death"), Category="Respawn")
	float RespawnDelay = 2.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0"))
	int32 MaxNumberOfEmptyModules = 2;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0"))
	int32 NumberOfModuleToSkipAtRespawn = 1;
};

USTRUCT(BlueprintType)
struct FCameraParameter
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "FOV for each screen possible based on number of rails"))
	TMap<int32, float> FOVParameters;
};

/**
 * 
 */
UCLASS()
class COUCHGAMEA3_API UPlayerVariablesPrimaryDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()
public :
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FShootParameter ShootParameters;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FAimParameter AimParameters;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FMovementParameter MovementParameters;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FJumpParameters JumpParameters;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGameZoneParameters GameZoneParameters;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FRespawnParameters RespawnParameters;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "Time during which the player is intangible"), Category="Score")
	float IntangibleTimer;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "How much score the player loose"), Category="Score")
	float ScoreToLoose;	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ForceUnits="%", ClampMin="0", ClampMax="100"), Category="Score")
	float CollisionPercentageSteal = 5.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ForceUnits="%", ClampMin="0", ClampMax="100"), Category="Score")
	float DieLostPercentage = 5.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FCameraParameter CameraParameters;
};
