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
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "boat speed when moveing forward"))
	float ForwardSpeed = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "boat speed when moveing backward"))
	float BackwardSpeed = 1.0f;
	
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
	float OutOfGameZoneSpeedMultiplicator = 3.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="MovementParameters|Physics", meta=(ForceUnits="cm/s²"))
	float OutOfGameZoneAcceleration = 100.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Physics", meta=(ForceUnits="cm/s²"))
	float OutOfGameZoneDeceleration = 100.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Physics")
	float BounceCollisionCoefficient = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Physics", meta=(ForceUnits="cm/s"))
	float MinSpeedDifferential = 100.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "speed modifier when mid air"))
	float AirSpeedMod = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "duration of the side jump", ClampMin = "0.01"))
	float SideJumpDuration = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "cooldown after landing until you can jump again", ClampMin = "0.01"))
	float JumpCoolDown = 0.1f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "minimum distance from cam"))
	float BoundMin = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "maximum distance from cam"))
	float BoundMax = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "side input minimum to get registered"))
	float MinInputSide = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "front/back input minimum to get registered"))
	float MinInputUpDown = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "duration of the jump", ClampMin = "0.01", ForceUnits="s"))
	float JumpDuration = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta =(ForceUnits="cm"))
	float MaxJumpHeight = 100;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<UCurveFloat> JumpCurve;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta =(ForceUnits="cm", ToolTip="Distance offset allowed to get back up on rails"))
	float JumpDistanceError = 50.0f;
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
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "invincibility time on respawn", ClampMin = "0"), Category = "Respawn")
	float RespawnInvincibilityTime = 2;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "how many modules will pass before the player respawns", ClampMin = "0", ClampMax = "10"), Category = "Respawn")
	int ModulesUntilRespawn = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ForceUnits="seconds", ToolTip="Time before respawning players after a death"), Category="Respawn")
	float RespawnDelay = 2.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FShootParameter ShootParameters;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FAimParameter AimParameters;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FMovementParameter MovementParameters;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "How much score the player loose"), Category="Shooted")
	float ScoreToLoose;	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "Time during which the player is intangible"), Category="Shooted")
	float IntangibleTimer;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ForceUnits="%", ClampMin="0", ClampMax="100"))
	float CollisionPercentageSteal = 5.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FCameraParameter CameraParameters;
};
