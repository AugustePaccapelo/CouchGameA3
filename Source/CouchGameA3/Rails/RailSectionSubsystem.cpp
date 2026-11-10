// Fill out your copyright notice in the Description page of Project Settings.


#include "RailSectionSubsystem.h"
#include "LevelSectionsSettings.h"
#include "RailJunction.h"
#include "RailSection.h"

// TODO:
// TRUC POUR DONNER LES SPLITS A SARAH
// LISTE DE NOMBRE DE RAIL DE GAUCHE -> DROITE

ARailSection* URailSectionSubsystem::CreateSections(int NumSections)
{
	const ULevelSectionsSettings* Settings = GetDefault<ULevelSectionsSettings>();
	TSubclassOf<ARailSection> Class = Settings->RailSection;
	TSubclassOf<ARailJunction> ClassJunc = Settings->RailJunction;
	
	float CurrentLength = 0;
	float LastLength = 0;
	
	FVector StartPosition = FVector::ZeroVector;
	FVector LevelDirection = FVector::ForwardVector;
	FVector LastPosition = FVector::ZeroVector;
	
	FRotator Rotation = LevelDirection.Rotation();
	
	ARailSection* FirstSection = nullptr;
	ARailSection* LastSection = nullptr;
	
	for (int i = 0; i < NumSections; ++i)
	{
		ARailSection* NewSection = nullptr;
		if (i == 10)
		{
			NewSection = GetWorld()->SpawnActor<ARailJunction>(ClassJunc);
			Class = Settings->RailSectionBis;
		}
		else
		{
			NewSection = GetWorld()->SpawnActor<ARailSection>(Class);
		}
		
		CurrentLength = NewSection->GetSectionLength();
		
		FVector Location = FVector::ZeroVector;
		
		if (i == 0)
		{
			FirstSection = NewSection;
			Location = StartPosition;
		}
		else
		{
			RailSections[i - 1]->ConnectModules(NewSection);
			
			Location = LastPosition + LevelDirection * (LastLength * 0.5f + CurrentLength * 0.5f);
			LastSection->GiveNextRailSection(NewSection);
		}
		
		RailSections.Add(NewSection);
		
		LastPosition = Location;
		LastLength = CurrentLength;
		LastSection = NewSection;
		
		NewSection->SetActorLocation(Location);
		NewSection->SetActorRotation(Rotation);
	}
	
	return FirstSection;
}