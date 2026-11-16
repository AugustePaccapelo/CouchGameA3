// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ShootablePrimaryDataAsset.generated.h"

/**
 * 
 */

USTRUCT(BlueprintType)
struct FShootableAsset
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip="Blueprint of the shootable"))
	TSubclassOf<AActor> ShootableBlueprint;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip="Amount of points to give to the player who destroy the shootable"))
	float Score = 10.0f;
};

UCLASS()
class COUCHGAMEA3_API UShootablePrimaryDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()
public :
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FShootableAsset> ShootableAssets;
};
