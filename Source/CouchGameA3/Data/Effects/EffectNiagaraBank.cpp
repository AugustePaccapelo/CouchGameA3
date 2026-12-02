// Fill out your copyright notice in the Description page of Project Settings.


#include "Data/Effects/EffectNiagaraBank.h"

TArray<FString> UEffectNiagaraBank::GetEffectOptions() const
{
	TArray<FString> Result;
	NiagaraEffects.GetKeys(Result);
	return Result;
}