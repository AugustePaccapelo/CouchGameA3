// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CouchGameA3/PC_ShootRail.h"
#include "Engine/DataAsset.h"
#include "PlayerVariablesPrimaryDataAsset.generated.h"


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
};
