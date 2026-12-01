// Fill out your copyright notice in the Description page of Project Settings.


#include "Data/Effects/EffectBank.h"
#include "EffectBankBase.h"
#include "Backend/CouchUtilities.h"

TArray<FString> UEffectBank::GetValueOptions(const TObjectPtr<UEffectBankBase> EffectBank)
{
	CHECK_PTR(EffectBank, TArray<FString>());
	return EffectBank->GetEffectOptions();
}
