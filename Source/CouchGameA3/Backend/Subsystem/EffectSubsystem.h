// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Data/Effects/EffectBank.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "EffectSubsystem.generated.h"

#define EFFECT_TRIGGER(EffectName, ...) EFFECT_TRIGGER_EXPAND(EffectName __VA_OPT__(,) __VA_ARGS__)
#define EFFECT_TRIGGER_EXPAND(EffectName, ...) { \
	for (FString EffectName##EffectName : EffectInfo.EffectName##Effects) \
	{ \
		Trigger##EffectName(EffectName##EffectName __VA_OPT__(,) __VA_ARGS__); \
	} \
}

#define EFFECT_LOAD_ARRAY(EffectName) EFFECT_LOAD_ARRAY_EXPAND(EffectName)
#define EFFECT_LOAD_ARRAY_EXPAND(EffectName) { \
	CHECK_PTR(EffectBank->EffectName##Bank) \
	for (auto EffectName##Pair : EffectBank->EffectName##Bank->EffectName##Effects) \
	{ \
		EffectName##Effects.Add(EffectName##Pair.Key, EffectName##Pair.Value.LoadSynchronous()); \
	} \
}

/**
 * 
 */
UCLASS()
class COUCHGAMEA3_API UEffectSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
	// ---------- VARIABLES ---------- \\
	
protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Effects")
	TMap<EEffects, FEffectInfo> Effects;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Effects")
	TMap<FString, TObjectPtr<UNiagaraSystem>> NiagaraEffects;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Effects")
	TMap<FString, TObjectPtr<USoundBase>> SoundEffects;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Effects")
	TMap<FString, TSubclassOf<UCameraShakeBase>> CameraShakeEffects;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Effects")
	TMap<FString, TObjectPtr<UForceFeedbackEffect>> HapticEffects;
	
	// ---------- FUNCTIONS ---------- \\
	
	// ----- Built-in ----- \\
	
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	
	// ----- Setup ----- \\
	
protected:
	UFUNCTION(BlueprintCallable, Category="Effects")
	virtual void LoadAssets();
	UFUNCTION(BlueprintCallable, Category="Effects")
	virtual void UnloadAssets();
	
	// ----- Triggers ----- \\
	
public:
	/**
	 * Trigger an effect using the given parameters.
	 * 
	 * @param EffectToTrigger Effect to trigger, set in the dev settings
	 * @param Location Location of the effect
	 * @param Rotation Rotation of the effect
	 * @param PlayerControllerId Id of the controller for Camera Shakes and Haptics
	 * @param Target Attach Niagaras to this target, if null use Location instead
	 * @param bIsSound2D Are sounds 2d, if false spawn them at Location instead
	 */
	UFUNCTION(BlueprintCallable, Category = "Effects")
	virtual void TriggerEffect(EEffects EffectToTrigger, FVector Location = FVector::ZeroVector, FRotator Rotation = FRotator::ZeroRotator, int32 PlayerControllerId = 0, USceneComponent* Target = nullptr, bool bIsSound2D = false);
	
public:
	UFUNCTION(BlueprintCallable, Category = "Effects", meta=(GetOptions="GetNiagaraEnumOptions"))
	virtual void TriggerNiagara(FString NiagaraToTrigger, FVector Location, FRotator Rotation, USceneComponent* Target);
	UFUNCTION(BlueprintCallable, Category = "Effects", meta=(GetOptions="GetSoundEnumOptions"))
	virtual void TriggerSound(FString SoundToTrigger, FVector Location, bool bIsSound2D);
	UFUNCTION(BlueprintCallable, Category = "Effects", meta=(GetOptions="GetCameraShakeEnumOptions"))
	virtual void TriggerCameraShake(FString CameraShakeToTrigger, int32 PlayerControllerId);
	UFUNCTION(BlueprintCallable, Category = "Effects", meta=(GetOptions="GetHapticEnumOptions"))
	virtual void TriggerHaptic(FString HapticToTrigger, int32 PlayerControllerId);
	
protected:
	UFUNCTION(BlueprintCallable, Category = "EffectSubsystem")
	virtual APlayerController* GetPlayerController(int32 PlayerControllerId);
};
