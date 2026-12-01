// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Backend/EffectDevSettings.h"
#include "Engine/DataAsset.h"
#include "EffectNiagaraBank.h"
#include "EffectSoundBank.h"
#include "EffectCameraShakeBank.h"
#include "EffectHapticBank.h"
#include "EffectBank.generated.h"

#define EFFECT_NIAGARA Niagara
#define EFFECT_SOUND Sound
#define EFFECT_CAMERA_SHAKE CameraShake
#define EFFECT_CONTROLLER_VIBRATION Haptic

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
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Effects", meta=(GetOptions="GetNiagaraOptions"))
	TArray<FString> NiagaraEffects;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Effects", meta=(GetOptions="GetSoundOptions"))
	TArray<FString> SoundEffects;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Effects", meta=(GetOptions="GetCameraShakeOptions"))
	TArray<FString> CameraShakeEffects;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Effects", meta=(GetOptions="GetHapticOptions"))
	TArray<FString> HapticEffects;
};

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