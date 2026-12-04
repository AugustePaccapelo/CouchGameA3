// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "EffectDevSettings.generated.h"

class UEffectBank;
/**
 * 
 */
UCLASS(config = Game, DefaultConfig, meta = (DisplayName = "Effects settings"))
class COUCHGAMEA3_API UEffectDevSettings : public UDeveloperSettings
{
	GENERATED_BODY()
	
	// ---------- VARIABLES ---------- \\
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Config)
 	TArray<TSoftObjectPtr<UEffectBank>> EffectBank;
};