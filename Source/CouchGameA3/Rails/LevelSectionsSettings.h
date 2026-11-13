// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "LevelSectionsSettings.generated.h"

class ARailMerge;
class URailSectionsDataAsset;
class ARailJunction;
class ARailSection;
/**
 * 
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Level Sections"))
class COUCHGAMEA3_API ULevelSectionsSettings : public UDeveloperSettings
{
	GENERATED_BODY()
	
public:
	UPROPERTY(Config, EditAnywhere, Category = "Sections")
	TSubclassOf<ARailSection> RailSection;
	UPROPERTY(Config, EditAnywhere, Category = "Sections")
	TSubclassOf<ARailSection> RailSectionBis;
	UPROPERTY(Config, EditAnywhere, Category = "Sections")
	TSubclassOf<ARailJunction> RailJunction;
	UPROPERTY(Config, EditAnywhere, Category = "Sections")
	TSubclassOf<ARailSection> MonoRail;
	UPROPERTY(Config, EditAnywhere, Category = "Sections")
	TSubclassOf<ARailSection> DoubleRail;
	UPROPERTY(Config, EditAnywhere, Category = "Sections")
	TSubclassOf<ARailMerge> RailMerge;
	
	UPROPERTY(Config, EditAnywhere, Category = "Sections")
	TSoftObjectPtr<URailSectionsDataAsset> RailsData;
	
	UPROPERTY(Config, EditAnywhere, Category = "Sections")
	TArray<TSubclassOf<ARailSection>> RailsSections;
};