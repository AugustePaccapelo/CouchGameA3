// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "LevelSectionsSettings.generated.h"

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
	float SectionsLength = 1500;
};
