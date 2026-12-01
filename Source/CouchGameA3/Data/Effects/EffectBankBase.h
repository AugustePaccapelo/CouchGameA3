// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "EffectBankBase.generated.h"

/**
 * 
 */
UCLASS()
class COUCHGAMEA3_API UEffectBankBase : public UPrimaryDataAsset
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintCallable)
	virtual TArray<FString> GetEffectOptions() const;
};