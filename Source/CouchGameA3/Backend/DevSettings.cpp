// Fill out your copyright notice in the Description page of Project Settings.


#include "DevSettings.h"

UDevSettings::UDevSettings()
{
	CategoryName = FName(TEXT("Game"));
}

bool UDevSettings::TryGetInputSchemeMapping(EInputScheme Scheme, FInputSchemeMapping& OutMapping) const
{
	for (const FInputSchemeMapping& Mapping : InputSchemeMappings)
	{
		if (Mapping.Scheme == Scheme)
		{
			OutMapping = Mapping;
			return true;
		}
	}
	return false;
}