// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "EffectBankBase.h"
#include "EffectSoundBank.generated.h"

/**
 * 
 */
UCLASS()
class COUCHGAMEA3_API UEffectSoundBank : public UEffectBankBase
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TMap<FString, TSoftObjectPtr<USoundBase>> SoundEffects;
	
	virtual TArray<FString> GetEffectOptions() const override;
};
