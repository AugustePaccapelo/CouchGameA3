// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "AudioSubsystem.generated.h"


class UAudioComponent;
class USoundBase;
class USoundClass;
class USoundCue;
class USoundMix;

/**
 * Owns the party's runtime audio settings and music playback.
 * Applies category volumes and initializes audio resources for each world.
 */

// EAudioCategory
UENUM(BlueprintType)
enum class EAudioCategory : uint8
{
	Master,
	Music,
	SFX,
};
UCLASS()
class COUCHGAMEA3_API UAudioSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
	
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Sets a sound category's volume, clamped to the range [0, 1].
	 * @param Category The sound category to update.
	 * @param Volume The target volume scale.
	 */
	UFUNCTION(BlueprintCallable, Category="Audio")
	void SetCategoryVolume(EAudioCategory Category, float Volume);

	UFUNCTION(BlueprintPure, Category="Audio")
	float GetCategoryVolume(EAudioCategory Category) const;

	/** Starts the requested music, replacing any track that is already playing.
	 * @param Music The music asset to play.
	 * @param FadeInTime The fade duration in seconds.
	 */
	UFUNCTION(BlueprintCallable, Category="Audio")
	void PlayMusic(USoundBase* Music, float FadeInTime = 1.f);

	/** Stops the current music with an optional fade-out.
	 * @param FadeOutTime The fade duration in seconds.
	 */
	UFUNCTION(BlueprintCallable, Category="Audio")
	void StopMusic(float FadeOutTime = 1.f);

	/** Plays a UI sound, optionally allowing it to continue across map changes.
	 * @param SoundCue The UI sound cue to play.
	 * @param bSurviveMap Whether the spawned sound should persist across level transitions.
	 */
	UFUNCTION(BlueprintCallable, Category="Audio")
	void PlayInterfaceSound(USoundCue* SoundCue, bool bSurviveMap = false);

private:
	// Loaded from UDevSettings in Initialize
	UPROPERTY()
	USoundMix* MasterSoundMix;

	UPROPERTY()
	USoundClass* SC_Master;

	UPROPERTY()
	USoundClass* SC_Music;

	UPROPERTY()
	USoundClass* SC_SFX;

	// Runtime volumes
	TMap<EAudioCategory, float> Volumes;
	bool bPendingInitialApply = true;

	// Active music component
	UPROPERTY()
	UAudioComponent* MusicComponent;

	USoundClass* GetSoundClassForCategory(EAudioCategory Category) const;
	void HandleWorldInitializedActors(const UWorld::FActorsInitializedParams& Params);
	void ApplyCategoryVolume(EAudioCategory Category, float Volume, float FadeTime);
	void ApplyAllCategoryVolumes();
};
