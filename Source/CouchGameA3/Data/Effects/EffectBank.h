// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Backend/EffectDevSettings.h"
#include "Engine/DataAsset.h"
#include "EffectNiagaraBank.h"
#include "EffectSoundBank.h"
#include "EffectCameraShakeBank.h"
#include "EffectHapticBank.h"
#include "Backend/Subsystem/EffectSubsystem.h"
#include "EffectBank.generated.h"

/**
 * 
 */
UCLASS()
class COUCHGAMEA3_API UEffectBank : public UPrimaryDataAsset
{
	GENERATED_BODY()
	
	// ---------- VARIABLES ---------- \\
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TMap<EEffects, FEffectInfo> Effects;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bank")
	TObjectPtr<UEffectNiagaraBank> NiagaraBank;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bank")
	TObjectPtr<UEffectSoundBank> SoundBank;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bank")
	TObjectPtr<UEffectCameraShakeBank> CameraShakeBank;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bank")
	TObjectPtr<UEffectHapticBank> HapticBank;
	
	// ---------- FUNCTIONS ---------- \\
	
protected:
	static TArray<FString> GetValueOptions(const TObjectPtr<UEffectBankBase> EffectBank);
	
	UFUNCTION()
	TArray<FString> GetNiagaraOptions() const { return GetValueOptions(NiagaraBank); }
	UFUNCTION()
	TArray<FString> GetSoundOptions() const { return GetValueOptions(SoundBank); }
	UFUNCTION()
	TArray<FString> GetCameraShakeOptions() const { return GetValueOptions(CameraShakeBank); }
	UFUNCTION()
	TArray<FString> GetHapticOptions() const { return GetValueOptions(HapticBank); }
};