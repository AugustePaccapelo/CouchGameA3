// Fill out your copyright notice in the Description page of Project Settings.


#include "Backend/EffectDevSettings.h"
#include "Engine/UserDefinedEnum.h"

TArray<FString> UEffectDevSettings::GetEnumValueOptions(const TSoftObjectPtr<UUserDefinedEnum> SoftEnum)
{
	TArray<FString> Options;

	if (!SoftEnum)
	{
		return Options;
	}
		
	UUserDefinedEnum* EnumClass = SoftEnum.LoadSynchronous();
	
	if (!EnumClass)
	{
		return Options;
	}

	for (int32 i = 0; i < EnumClass->NumEnums(); ++i)
	{
		if (EnumClass->HasMetaData(TEXT("Hidden"), i))
		{
			continue;
		}

		Options.Add(EnumClass->GetDisplayNameTextByIndex(i).ToString());
	}

	return Options;
}