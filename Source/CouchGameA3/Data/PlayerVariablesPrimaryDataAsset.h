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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "boat and camera speed in 1st phase"))
	float PhaseSpeed1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "boat and camera speed in 2nd phase"))
	float PhaseSpeed2;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "boat and camera speed in 3rd phase"))
	float PhaseSpeed3;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "boat speed when moveing forward"))
	float ForwardSpeed;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "boat speed when moveing backward"))
	float BackwardSpeed;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "speed modifier when mid air"))
	float AirSpeedMod;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "minimum distance from cam"))
	float BoundMin;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "maximum distance from cam"))
	float BoundMax;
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
};
