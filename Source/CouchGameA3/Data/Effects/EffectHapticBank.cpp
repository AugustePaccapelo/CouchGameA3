// Fill out your copyright notice in the Description page of Project Settings.


#include "Data/Effects/EffectHapticBank.h"

TArray<FString> UEffectHapticBank::GetEffectOptions() const
{
	TArray<FString> Result;
	HapticEffects.GetKeys(Result);
	return Result;
}