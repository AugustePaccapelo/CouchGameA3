// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "SoundDevSettings.generated.h"

/**
 * 
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Sound settings"))
class COUCHGAMEA3_API USoundDevSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(Config, EditAnywhere, meta=(Category="Audio"))
	TSoftObjectPtr<USoundMix> MasterSoundMix;
	
	UPROPERTY(Config, EditAnywhere, meta=(Category="Audio"))
	TSoftObjectPtr<USoundClass> SC_Master;
	
	UPROPERTY(Config, EditAnywhere, meta=(Category="Audio"))
	TSoftObjectPtr<USoundClass> SC_Music;
	
	UPROPERTY(Config, EditAnywhere, meta=(Category="Audio"))
	TSoftObjectPtr<USoundClass> SC_SFX;
	
	UPROPERTY(Config, EditAnywhere, meta=(Category="Audio", ClampMin="0.0", ClampMax="1.0", UIMin="0.0", UIMax="1.0"))
	float DefaultMasterVolume = 1.f;
	
	UPROPERTY(Config, EditAnywhere, meta=(Category="Audio", ClampMin="0.0", ClampMax="1.0", UIMin="0.0", UIMax="1.0"))
	float DefaultMusicVolume = 0.25f;
	
	UPROPERTY(Config, EditAnywhere, meta=(Category="Audio", ClampMin="0.0", ClampMax="1.0", UIMin="0.0", UIMax="1.0"))
	float DefaultSFXVolume = 0.7f;
};
