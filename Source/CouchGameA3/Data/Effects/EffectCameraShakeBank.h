// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "EffectBankBase.h"
#include "EffectCameraShakeBank.generated.h"

/**
 * 
 */
UCLASS()
class COUCHGAMEA3_API UEffectCameraShakeBank : public UEffectBankBase
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TMap<FString, TSubclassOf<UCameraShakeBase>> CameraShakeEffects;
	
	virtual TArray<FString> GetEffectOptions() const override;
};