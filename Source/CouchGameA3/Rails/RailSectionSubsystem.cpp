// Fill out your copyright notice in the Description page of Project Settings.


#include "RailSectionSubsystem.h"

#include "LevelSectionsSettings.h"
#include "RailSection.h"

ARailSection* URailSectionSubsystem::CreateSections(int NumSections)
{
	const ULevelSectionsSettings* Settings = GetDefault<ULevelSectionsSettings>();
	TSubclassOf<ARailSection> Class = Settings->RailSection;
	float SectionsLength = Settings->SectionsLength;
	
	ARailSection* FirstSection = nullptr;
	
	for (int i = 0; i < NumSections; ++i)
	{
		FVector Location(SectionsLength * i, 0.0f, 0.0f);
		FRotator Rotation(0.0f, 0.0f, 0.0f);
		ARailSection* NewSection = GetWorld()->SpawnActor<ARailSection>(Class, Location, Rotation);
		
		if (i == 0)
		{
			FirstSection = NewSection;
		}
		else
		{
			RailSections[i - 1]->ConnectModules(NewSection);
		}
		
		RailSections.Add(NewSection);
	}
	
	return FirstSection;
}
