// Fill out your copyright notice in the Description page of Project Settings.


#include "EffectSubsystem.h"
#include "NiagaraFunctionLibrary.h"
#include "Backend/CouchUtilities.h"
#include "Backend/LobbySubsystem.h"
#include "Data/Effects/EffectBank.h"
#include "Kismet/GameplayStatics.h"

void FEffectInfo::AddOtherEffectInfo(const FEffectInfo& Other)
{
	NiagaraEffects.Append(Other.NiagaraEffects);
	SoundEffects.Append(Other.SoundEffects);
	CameraShakeEffects.Append(Other.CameraShakeEffects);
	HapticEffects.Append(Other.HapticEffects);
}

// ----- Built-in ----- \\

void UEffectSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	LoadAssets();
}

void UEffectSubsystem::Deinitialize()
{
	UnloadAssets();

	Super::Deinitialize();
}

// ----- Setup ----- \\

void UEffectSubsystem::LoadAssets()
{
	const UEffectDevSettings* EffectsSettings = GetDefault<UEffectDevSettings>();
	
	TArray<TSoftObjectPtr<UEffectBank>> EffectBanksArray = EffectsSettings->EffectBank;

	for (TSoftObjectPtr<UEffectBank> EffectBankSoft: EffectBanksArray)
	{
		UEffectBank* EffectBank = EffectBankSoft.LoadSynchronous();
		
		CHECK_PTR_UOBJECT(EffectBank)
		
		for (TPair<EEffects, FEffectInfo> EffectInfoTest : EffectBank->Effects)
		{
			if (Effects.Contains(EffectInfoTest.Key))
			{
				Effects[EffectInfoTest.Key].AddOtherEffectInfo(EffectInfoTest.Value);
			}
			else
			{
				Effects.Add(EffectInfoTest.Key, EffectInfoTest.Value);
			}
		}
		
		EFFECT_LOAD_ARRAY(EFFECT_NIAGARA, EffectBank)
		EFFECT_LOAD_ARRAY(EFFECT_SOUND, EffectBank)
		EFFECT_LOAD_ARRAY(EFFECT_CONTROLLER_VIBRATION, EffectBank)
		
		CHECK_PTR_UOBJECT(EffectBank->CameraShakeBank)
		
		for (TPair<FString, TSubclassOf<UCameraShakeBase>> ShakeEffect : EffectBank->CameraShakeBank->CameraShakeEffects)
		{
			if (!CameraShakeEffects.Contains(ShakeEffect.Key))
			{
				CameraShakeEffects.Add(ShakeEffect);
			}
		}
	}
}

void UEffectSubsystem::UnloadAssets()
{
	Effects.Empty();
	NiagaraEffects.Empty();
	SoundEffects.Empty();
	HapticEffects.Empty();
	CameraShakeEffects.Empty();
}

void UEffectSubsystem::EnsureLobbySubsystem()
{
	if (IsValid(LobbySubsystem))
	{
		return;
	}

	CHECK_PTR_UOBJECT(GetGameInstance())

	LobbySubsystem = GetGameInstance()->GetSubsystem<ULobbySubsystem>();
}

// ----- Triggers ----- \\

void UEffectSubsystem::TriggerEffect(EEffects EffectToTrigger, FVector Location, FVector Scale, FRotator Rotation,
                                     int32 PlayerControllerId, USceneComponent* Target, bool bIsSound2D)
{
	if (!Effects.Contains(EffectToTrigger))
	{
		COUCH_LOG_ERROR("EffectToTrigger to trigger is not set.", SHOW_EFFECTS_ERRORS)
		return;
	}

	FEffectInfo EffectInfo = Effects[EffectToTrigger];

	EFFECT_TRIGGER(EFFECT_NIAGARA, Location, Scale, Rotation, Target)
	EFFECT_TRIGGER(EFFECT_SOUND, Location, bIsSound2D)
	EFFECT_TRIGGER(EFFECT_CAMERA_SHAKE, PlayerControllerId)
	EFFECT_TRIGGER(EFFECT_CONTROLLER_VIBRATION, PlayerControllerId)
}

void UEffectSubsystem::TriggerNiagara(FString NiagaraToTrigger, FVector Location, FVector Scale, FRotator Rotation, USceneComponent* Target)
{
	CHECK_WORLD()

	if (!NiagaraEffects.Contains(NiagaraToTrigger))
	{
		COUCH_LOG_ERROR("Niagara effect to trigger is not set.", SHOW_EFFECTS_ERRORS)
		return;
	}

	TObjectPtr<UNiagaraSystem> NiagaraToSpawn = NiagaraEffects[NiagaraToTrigger];

	CHECK_PTR_UOBJECT(NiagaraToSpawn)

	if (IsValid(Target))
	{
		UNiagaraFunctionLibrary::SpawnSystemAttached(NiagaraToSpawn, Target, NAME_None, Location, Rotation,
		                                             EAttachLocation::KeepRelativeOffset, true);
	}
	else
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), NiagaraToSpawn, Location, Rotation, Scale);
	}
}

void UEffectSubsystem::TriggerSound(FString SoundToTrigger, FVector Location, bool bIsSound2D)
{
	CHECK_WORLD()

	if (!SoundEffects.Contains(SoundToTrigger))
	{
		COUCH_LOG_ERROR("SoundToTrigger effect to trigger is not set.", SHOW_EFFECTS_ERRORS)
		return;
	}

	TObjectPtr<USoundBase> SoundToPlay = SoundEffects[SoundToTrigger];

	CHECK_PTR_UOBJECT(SoundToPlay)

	UGameplayStatics::PlaySoundAtLocation(GetWorld(), SoundToPlay, Location);
}

void UEffectSubsystem::TriggerCameraShake(FString CameraShakeToTrigger, int32 PlayerControllerId)
{
	if (!CameraShakeEffects.Contains(CameraShakeToTrigger))
	{
		COUCH_LOG_ERROR("Camera shake effect to trigger is not set.", SHOW_EFFECTS_ERRORS)
		return;
	}

	TSubclassOf<UCameraShakeBase> CameraShake = CameraShakeEffects[CameraShakeToTrigger];

	CHECK_PTR_UOBJECT(CameraShake)

	APlayerController* PlayerController = GetPlayerController(PlayerControllerId);

	CHECK_PTR_UOBJECT(PlayerController)

	PlayerController->ClientStartCameraShake(CameraShake);
}

void UEffectSubsystem::TriggerHaptic(FString HapticToTrigger, int32 PlayerControllerId)
{
	if (!bIsHapticActive)
	{
		return;
	}
	
	if (!HapticEffects.Contains(HapticToTrigger))
	{
		COUCH_LOG_ERROR("Haptic effect to trigger is not set.", SHOW_EFFECTS_ERRORS)
		return;
	}

	TObjectPtr<UForceFeedbackEffect> HapticEffect = HapticEffects[HapticToTrigger];

	CHECK_PTR_UOBJECT(HapticEffect)

	EnsureLobbySubsystem();
	
	CHECK_PTR_UOBJECT(LobbySubsystem);
	
	APlayerController* PlayerController = LobbySubsystem->GetPlayerControllerForHaptic(PlayerControllerId);
	
	if (IsValid(PlayerController))
	{
		PlayerController->ClientPlayForceFeedback(HapticEffect);
	}
	
	//CHECK_PTR_UOBJECT(PlayerController)
	
	//PlayerController->ClientPlayForceFeedback(HapticEffect);
}

void UEffectSubsystem::SetIsHapticActive(bool bIsActive)
{
	bIsHapticActive = bIsActive;
}

bool UEffectSubsystem::GetIsHapticActive() const
{
	return bIsHapticActive;
}

APlayerController* UEffectSubsystem::GetPlayerController(int32 PlayerControllerId)
{
	CHECK_WORLD(nullptr)

	EnsureLobbySubsystem();

	CHECK_PTR_UOBJECT(LobbySubsystem, nullptr);

	return LobbySubsystem->GetPlayerControllerForPlayerIndex(PlayerControllerId);
}
