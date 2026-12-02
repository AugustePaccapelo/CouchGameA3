// Fill out your copyright notice in the Description page of Project Settings.


#include "Data/Effects/EffectSoundBank.h"

TArray<FString> UEffectSoundBank::GetEffectOptions() const
{
	TArray<FString> Result;
	SoundEffects.GetKeys(Result);
	return Result;
}