// Fill out your copyright notice in the Description page of Project Settings.


#include "AudioSubsystem.h"

#include "Backend/SoundDevSettings.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundCue.h"
#include "Sound/SoundMix.h"


// Load configured audio assets and establish the initial volume state for the game instance.
void UAudioSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	// UE: delegate bindings must be removed during subsystem teardown to avoid callbacks into a dead UObject.
	FWorldDelegates::OnWorldInitializedActors.AddUObject(this, &UAudioSubsystem::HandleWorldInitializedActors);
	
	const USoundDevSettings* Settings = GetDefault<USoundDevSettings>();
	if (Settings)
	{
		MasterSoundMix = Settings->MasterSoundMix.LoadSynchronous();
		SC_Master = Settings->SC_Master.LoadSynchronous();
		SC_Music = Settings->SC_Music.LoadSynchronous();
		SC_SFX = Settings->SC_SFX.LoadSynchronous();
		Volumes.Add(EAudioCategory::Master, FMath::Clamp(Settings->DefaultMasterVolume, 0.f, 1.f));
		Volumes.Add(EAudioCategory::Music, FMath::Clamp(Settings->DefaultMusicVolume, 0.f, 1.f));
		Volumes.Add(EAudioCategory::SFX, FMath::Clamp(Settings->DefaultSFXVolume, 0.f, 1.f));
	}
	else 
	{
		// Fallback defaults if settings are unavailable.
		Volumes.Add(EAudioCategory::Master, 1.f);
		Volumes.Add(EAudioCategory::Music, 1.f);
		Volumes.Add(EAudioCategory::SFX, 1.f);
	}

	// Push the mix once — it stays active for the entire game session
	if (MasterSoundMix)
	{
		UObject* WorldContextObject = GetWorld();
		if (!WorldContextObject)
		{
			WorldContextObject = GetGameInstance();
		}
		UGameplayStatics::PushSoundMixModifier(WorldContextObject, MasterSoundMix);
	}

	// Apply now if a world is already valid; otherwise defer until first runtime usage.
	ApplyAllCategoryVolumes();
}

// Unbind world notifications and release the subsystem's transient audio state.
void UAudioSubsystem::Deinitialize()
{
	FWorldDelegates::OnWorldInitializedActors.RemoveAll(this);
	MusicComponent = nullptr;
	Volumes.Reset();

	Super::Deinitialize();
}

// Store a clamped setting and apply it to the active sound mix when audio is available.
void UAudioSubsystem::SetCategoryVolume(EAudioCategory Category, float Volume)
{
	Volume = FMath::Clamp(Volume, 0.f, 1.f);
	Volumes[Category] = Volume;

	if (!MasterSoundMix)
	{
		return;
	}

	ApplyCategoryVolume(Category, Volume, 0.1f);
}

// Apply one category override to the current world's sound mix.
void UAudioSubsystem::ApplyCategoryVolume(EAudioCategory Category, float Volume, float FadeTime)
{
	if (!MasterSoundMix)
	{
		return;
	}

	UObject* WorldContextObject = GetWorld();
	if (!WorldContextObject || !GetWorld()->bAllowAudioPlayback)
	{
		return;
	}

	// Re-push to guarantee the modifier is active on the current world/audio device.
	UGameplayStatics::PushSoundMixModifier(WorldContextObject, MasterSoundMix);

	USoundClass* TargetSoundClass = GetSoundClassForCategory(Category);
	if (!TargetSoundClass)
	{
		return;
	}

	UGameplayStatics::SetSoundMixClassOverride(
		WorldContextObject,
		MasterSoundMix,
		TargetSoundClass,
		Volume,       // VolumeScale
		1.f,          // PitchScale — leave at 1
		FadeTime,
		true          // bApplyToChildren
	);

	// Optionally: SaveGame call here
}

float UAudioSubsystem::GetCategoryVolume(EAudioCategory Category) const
{
	const float* Found = Volumes.Find(Category);
	return Found ? *Found : 1.f;
}

// Start a new music component, fading out the previous track when necessary.
void UAudioSubsystem::PlayMusic(USoundBase* Music, float FadeInTime)
{
	if (!Music)
	{
		return;
	}

	if (bPendingInitialApply)
	{
		ApplyAllCategoryVolumes();
	}

	if (MusicComponent && MusicComponent->IsPlaying() && MusicComponent->Sound == Music)
	{
		return;
	}

	if (MusicComponent && MusicComponent->IsPlaying())
	{
		MusicComponent->FadeOut(FadeInTime, 0.f);
	}

	MusicComponent = UGameplayStatics::SpawnSound2D(
		GetWorld(),
		Music,
		1.f,
		1.f,
		0.f,
		nullptr,
		true
	);

	if (MusicComponent)
	{
		if (FadeInTime > 0.f)
		{
			MusicComponent->FadeIn(FadeInTime);
		}
		else
		{
			MusicComponent->Play();
		}
	}
}

void UAudioSubsystem::StopMusic(float FadeOutTime)
{
	if (!MusicComponent)
	{
		return;
	}

	if (FadeOutTime > 0.f)
	{
		MusicComponent->FadeOut(FadeOutTime, 0.f);
	}
	else
	{
		MusicComponent->Stop();
	}

	MusicComponent = nullptr;
}

// Play a UI cue using the game instance when it must survive a map transition.
void UAudioSubsystem::PlayInterfaceSound(USoundCue* SoundCue, bool bSurviveMap)
{
	UGameInstance* GameInstance = GetGameInstance();
	if (!SoundCue || !GameInstance)
	{
		return;
	}

	if (!bSurviveMap)
	{
		UGameplayStatics::PlaySound2D(GameInstance, SoundCue);
		return;
	}

	UGameplayStatics::SpawnSound2D(
		GameInstance,
		SoundCue,
		1.f,
		1.f,
		0.f,
		nullptr,
		true,
		true
	);
}

USoundClass* UAudioSubsystem::GetSoundClassForCategory(EAudioCategory Category) const
{
	switch (Category)
	{
	case EAudioCategory::Master:
		return SC_Master;
	case EAudioCategory::Music:
		return SC_Music;
	case EAudioCategory::SFX:
		return SC_SFX;
	default:
		return nullptr;
	}
}

// Apply all remembered category volumes once the current world can play audio.
void UAudioSubsystem::ApplyAllCategoryVolumes()
{
	if (!MasterSoundMix || !GetWorld() || !GetWorld()->bAllowAudioPlayback)
	{
		bPendingInitialApply = true;
		return;
	}

	ApplyCategoryVolume(EAudioCategory::Master, GetCategoryVolume(EAudioCategory::Master), 0.f);
	ApplyCategoryVolume(EAudioCategory::Music, GetCategoryVolume(EAudioCategory::Music), 0.f);
	ApplyCategoryVolume(EAudioCategory::SFX, GetCategoryVolume(EAudioCategory::SFX), 0.f);
	bPendingInitialApply = false;
}

// Retry the initial volume application when this subsystem's world finishes actor initialization.
void UAudioSubsystem::HandleWorldInitializedActors(const UWorld::FActorsInitializedParams& Params)
{
	if (Params.World && Params.World == GetWorld())
	{
		ApplyAllCategoryVolumes();
	}
}