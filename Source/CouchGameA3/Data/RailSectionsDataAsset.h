// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CouchGameA3/Rails/RailSection.h"
#include "Engine/DataAsset.h"
#include "RailSectionsDataAsset.generated.h"

/**
 * 
 */
UCLASS()
class COUCHGAMEA3_API URailSectionsDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TMap<FName, FRailSectionData> Sections;
};
