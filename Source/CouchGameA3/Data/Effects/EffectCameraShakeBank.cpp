// Fill out your copyright notice in the Description page of Project Settings.


#include "Data/Effects/EffectCameraShakeBank.h"

TArray<FString> UEffectCameraShakeBank::GetEffectOptions() const
{
	TArray<FString> Result;
	CameraShakeEffects.GetKeys(Result);
	return Result;
}