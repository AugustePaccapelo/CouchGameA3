// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "EffectDevSettings.generated.h"

#define EFFECT_NIAGARA Niagara
#define EFFECT_SOUND Sound
#define EFFECT_CAMERA_SHAKE CameraShake
#define EFFECT_CONTROLLER_VIBRATION Haptic

class UUserDefinedEnum;
class UNiagaraSystem;
class USoundCue;
class UCameraShakeBase;
class UForceFeedbackEffect;

UENUM(BlueprintType)
enum class EEffects : uint8
{
	None,
	Shoot, // Dans le BP PC_ShootRail
	ShootMiss, // Dans le BP PC_ShootRail
	JumpStart, // Dans le PlayerPawn.cpp
	JumpEnd, // Dans le PlayerPawn.cpp
	CrystalHit, // Dans BP_CrystalParent
	CrystalHitSmall, // Dans BP_WeakCrystal
	CrystalHitMedium, // Dans BP_MediumCrystal
	CrystalHitLarge, // Dans BP_StrongCrystal
	CrystalDestroyed, // Dans BP_CrystalParent
	ChestHit, // Dans BP_Coffre
	ChestOpen, // Dans BP_Coffre
	GoodChestOpen, // Dans BP_Coffre
	BadChestOpen, // Dans BP_Coffre
	MineExplose, // BP_Mine => TriggerExplosionEffect
	PlayerDieFromMine, // BP_Mine
	PlayerFeelMineExplosion, // BP_Mine => TriggerMineFeel
	PlayerShotMine, // BP_Mine => BehaviorOnHit
	PlayerGotHit, // PlayerPawn.cpp => BehaviorOnHit_Implementation
	PlayerHitPlayer, // PlayerPawn.cpp => BehaviorOnHit_Implementation
	PlayerDie, // PlayerPawn.cpp => Die
	PlayerCollision, // TODO
	Puddle, // TODO
	Accelerate, // TODO
	Decelerate, // TODO
};

USTRUCT(BlueprintType)
struct FEffectInfo
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Effects", meta=(GetOptions="GetNiagaraEnumOptions"))
	TArray<FString> NiagaraEffects;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Effects", meta=(GetOptions="GetSoundEnumOptions"))
	TArray<FString> SoundEffects;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Effects", meta=(GetOptions="GetCameraShakeEnumOptions"))
	TArray<FString> CameraShakeEffects;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Effects", meta=(GetOptions="GetHapticEnumOptions"))
	TArray<FString> HapticEffects;
};

/**
 * 
 */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "Effects settings"))
class COUCHGAMEA3_API UEffectDevSettings : public UDeveloperSettings
{
	GENERATED_BODY()
	
	// ---------- VARIABLES ---------- \\
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Config)
	TMap<EEffects, FEffectInfo> Effects;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Config, Category="Niagara")
	TSoftObjectPtr<UUserDefinedEnum> NiagaraEnum;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Config, Category="Niagara", meta=(GetOptions="GetNiagaraEnumOptions"))
	TMap<FString, TSoftObjectPtr<UNiagaraSystem>> NiagaraEffects;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Config, Category="Sound")
	TSoftObjectPtr<UUserDefinedEnum> SoundEnum;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Config, Category="Sound", meta=(GetOptions="GetSoundEnumOptions"))
	TMap<FString, TSoftObjectPtr<USoundBase>> SoundEffects;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Config, Category="CameraShake")
	TSoftObjectPtr<UUserDefinedEnum> CameraShakeEnum;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Config, Category="CameraShake", meta=(GetOptions="GetCameraShakeEnumOptions"))
	TMap<FString, TSubclassOf<UCameraShakeBase>> CameraShakeEffects;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Config, Category="ControllerVibration")
	TSoftObjectPtr<UUserDefinedEnum> HapticEnum;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Config, Category="ControllerVibration", meta=(GetOptions="GetHapticEnumOptions"))
	TMap<FString, TSoftObjectPtr<UForceFeedbackEffect>> HapticEffects;
	
	// ---------- FUNCTIONS ---------- \\
	
protected:
	static TArray<FString> GetEnumValueOptions(const TSoftObjectPtr<UUserDefinedEnum> SoftEnum);
	
	UFUNCTION()
	TArray<FString> GetNiagaraEnumOptions() const { return GetEnumValueOptions(NiagaraEnum); }
	UFUNCTION()
	TArray<FString> GetSoundEnumOptions() const { return GetEnumValueOptions(SoundEnum); }
	UFUNCTION()
	TArray<FString> GetCameraShakeEnumOptions() const { return GetEnumValueOptions(CameraShakeEnum); }
	UFUNCTION()
	TArray<FString> GetHapticEnumOptions() const { return GetEnumValueOptions(HapticEnum); }
};