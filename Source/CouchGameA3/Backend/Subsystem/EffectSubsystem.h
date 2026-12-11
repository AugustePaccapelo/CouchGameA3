// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "EffectSubsystem.generated.h"

#define EFFECT_NIAGARA Niagara
#define EFFECT_SOUND Sound
#define EFFECT_CAMERA_SHAKE CameraShake
#define EFFECT_CONTROLLER_VIBRATION Haptic

#define SHOW_EFFECTS_ERRORS false

#define EFFECT_TRIGGER(EffectName, ...) EFFECT_TRIGGER_EXPAND(EffectName __VA_OPT__(,) __VA_ARGS__)
#define EFFECT_TRIGGER_EXPAND(EffectName, ...) { \
	for (FString EffectName##EffectName : EffectInfo.EffectName##Effects) \
	{ \
		Trigger##EffectName(EffectName##EffectName __VA_OPT__(,) __VA_ARGS__); \
	} \
}

#define EFFECT_LOAD_ARRAY(EffectName, EffectBank) EFFECT_LOAD_ARRAY_EXPAND(EffectName, EffectBank)
#define EFFECT_LOAD_ARRAY_EXPAND(EffectName, EffectBank) { \
	CHECK_PTR(EffectBank) \
	CHECK_PTR(EffectBank->EffectName##Bank) \
	for (auto EffectName##Pair : EffectBank->EffectName##Bank->EffectName##Effects) \
	{ \
		if (!EffectName##Effects.Contains(EffectName##Pair.Key)) \
		{ \
			EffectName##Effects.Add(EffectName##Pair.Key, EffectName##Pair.Value.LoadSynchronous()); \
		} \
	} \
}

class ULobbySubsystem;
class UNiagaraSystem;

UENUM(BlueprintType)
enum class EEffects : uint8
{
	None,
	Shoot, // BP PC_ShootRail
	ShootMiss, // BP PC_ShootRail
	JumpStart, // PlayerPawn.cpp
	JumpEnd, // PlayerPawn.cpp
	CrystalHit, // BP_CrystalParent
	CrystalHitSmall, // BP_WeakCrystal
	CrystalHitMedium, // BP_MediumCrystal
	CrystalHitLarge, // BP_StrongCrystal
	CrystalDestroyed, // BP_CrystalParent
	ChestHit, // BP_Coffre
	ChestOpen, // BP_Coffre
	GoodChestOpen, // BP_Coffre
	BadChestOpen, // BP_Coffre
	MineExplose, // BP_Mine => TriggerExplosionEffect
	PlayerDieFromMine, // BP_Mine
	PlayerFeelMineExplosion, // BP_Mine => TriggerMineFeel
	PlayerShotMine, // BP_Mine => BehaviorOnHit
	PlayerGotHit, // PlayerPawn.cpp => BehaviorOnHit_Implementation
	PlayerHitPlayer, // PlayerPawn.cpp => BehaviorOnHit_Implementation
	PlayerDie, // PlayerPawn.cpp => Die
	PlayerCollisionPrimary, // PlayerPawn.cpp => TriggerCollisionEffect
	Puddle, // Cut
	Accelerate, // PlayerPawn.cpp => ApplyAcceleration
	Decelerate, // PlayerPawn.cpp => ApplyDeceleration
	PlayerCollisionSecondary, // PlayerPawn.cpp => TriggerCollisionEffect
	PlayerGainScore, // APC_ShootRail.cpp => UpdateScore
	PlayerLooseScore, // APC_ShootRail.cpp => UpdateScore
};

USTRUCT(BlueprintType)
struct FEffectInfo
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Effects", meta=(GetOptions="GetNiagaraOptions"))
	TArray<FString> NiagaraEffects;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Effects", meta=(GetOptions="GetSoundOptions"))
	TArray<FString> SoundEffects;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Effects", meta=(GetOptions="GetCameraShakeOptions"))
	TArray<FString> CameraShakeEffects;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Effects", meta=(GetOptions="GetHapticOptions"))
	TArray<FString> HapticEffects;
	
	void AddOtherEffectInfo(const FEffectInfo& Other);
};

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
	
	UPROPERTY(BlueprintReadOnly, Category="Effects")
	TObjectPtr<ULobbySubsystem> LobbySubsystem;
	
	UPROPERTY(BlueprintReadWrite, Category="Effects")
	bool bIsHapticActive = true;
	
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
	
	UFUNCTION(BlueprintCallable, Category="Effects")
	virtual void EnsureLobbySubsystem(); 
	
	// ----- Triggers ----- \\
	
public:
	/**
	 * Trigger an effect using the given parameters.
	 * 
	 * @param EffectToTrigger Effect to trigger, set in the dev settings
	 * @param Location Location of the effect
	 * @param Scale Scale of visual effects
	 * @param Rotation Rotation of the effect
	 * @param PlayerControllerId Id of the controller for Camera Shakes and Haptics
	 * @param Target Attach Niagaras to this target, if null use Location instead
	 * @param bIsSound2D Are sounds 2d, if false spawn them at Location instead
	 */
	UFUNCTION(BlueprintCallable, Category = "Effects")
	virtual void TriggerEffect(EEffects EffectToTrigger, FVector Location = FVector::ZeroVector, FVector Scale = FVector(1), FRotator Rotation = FRotator::ZeroRotator, int32 PlayerControllerId = 0, USceneComponent* Target = nullptr, bool bIsSound2D = false);
	
public:
	UFUNCTION(BlueprintCallable, Category = "Effects", meta=(GetOptions="GetNiagaraEnumOptions"))
	virtual void TriggerNiagara(FString NiagaraToTrigger, FVector Location, FVector Scale, FRotator Rotation, USceneComponent* Target);
	UFUNCTION(BlueprintCallable, Category = "Effects", meta=(GetOptions="GetSoundEnumOptions"))
	virtual void TriggerSound(FString SoundToTrigger, FVector Location, bool bIsSound2D);
	UFUNCTION(BlueprintCallable, Category = "Effects", meta=(GetOptions="GetCameraShakeEnumOptions"))
	virtual void TriggerCameraShake(FString CameraShakeToTrigger, int32 PlayerControllerId);
	UFUNCTION(BlueprintCallable, Category = "Effects", meta=(GetOptions="GetHapticEnumOptions"))
	virtual void TriggerHaptic(FString HapticToTrigger, int32 PlayerControllerId);
	
	UFUNCTION(BlueprintCallable, Category = "Effects")
	virtual void SetIsHapticActive(bool bIsActive);
	UFUNCTION(BlueprintPure, Category = "Effects")
	virtual bool GetIsHapticActive() const;
	
protected:
	UFUNCTION(BlueprintCallable, Category = "EffectSubsystem")
	virtual APlayerController* GetPlayerController(int32 PlayerControllerId);
};
