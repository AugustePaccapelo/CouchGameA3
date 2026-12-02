// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "EffectBankBase.h"
#include "EffectNiagaraBank.generated.h"

class UNiagaraSystem;
/**
 * 
 */
UCLASS()
class COUCHGAMEA3_API UEffectNiagaraBank : public UEffectBankBase
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TMap<FString, TSoftObjectPtr<UNiagaraSystem>> NiagaraEffects;
	
	virtual TArray<FString> GetEffectOptions() const override;
};
