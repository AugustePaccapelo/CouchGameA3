// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "EffectBankBase.h"
#include "EffectHapticBank.generated.h"

/**
 * 
 */
UCLASS()
class COUCHGAMEA3_API UEffectHapticBank : public UEffectBankBase
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TMap<FString, TSoftObjectPtr<UForceFeedbackEffect>> HapticEffects;
	
	virtual TArray<FString> GetEffectOptions() const override;
};
