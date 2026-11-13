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
	
	FVector StartPosition = FVector::ZeroVector;
	FVector LevelDirection = FVector::ForwardVector;
	FRotator Rotation = LevelDirection.Rotation();
	
	FirstSection = nullptr;
	
	FirstSection = GetWorld()->SpawnActor<ARailSection>(Settings->RailSection);
	float SectionLength = FirstSection->GetSectionLength();
	float SectionWidth = FirstSection->GetSectionWidth();
	
	FirstSection->SetActorLocation(StartPosition);
	FirstSection->SetActorRotation(Rotation);
	
	RailSections.Add(FirstSection);
	
	RailPaths.Add({4, 1, FirstSection, true, ERailJunctionDirection::Front});
	
	ARailSection* NewSection = nullptr;
	for (int i = 1; i < 20; ++i)
	{
		TMap<FRailPath*, int32> PathToAdd;
		TArray<FRailPath> TempPaths;
		
		for (FRailPath& Path : RailPaths)
		{
			// TODO: Fix position of junctions & connected sections
			if (i == 5 && Path.bIsMainPath)
			{
				ARailJunction* NewJunction = GetWorld()->SpawnActor<ARailJunction>(Settings->RailJunction);
				
				NewJunction->SetActorRotation(Rotation);
				NewJunction->SetActorLocation(Path.LastSection->GetActorLocation() + LevelDirection * SectionLength);
				
				TArray<int32> NumRails = NewJunction->GetRailsSeperation();
				Path.NumRails = NumRails[1];
				Path.LastSection = NewJunction;
				Path.Direction = ERailJunctionDirection::Front;
				
				if (NumRails[0] != 0)
				{
					TempPaths.Add({
					NumRails[0], 1, NewJunction, false, ERailJunctionDirection::Left
					});
					PathToAdd.Add(&TempPaths.Last(), -1);
				}
				if (NumRails[2] != 0)
				{
					TempPaths.Add({
					NumRails[2], 1, NewJunction, false, ERailJunctionDirection::Right
					});
					PathToAdd.Add(&TempPaths.Last(), 1);
				}
			}
			else
			{
				TSubclassOf<ARailSection> SectionClass = nullptr;
				switch (Path.NumRails)
				{
				case 1:
					SectionClass = Settings->MonoRail;
					break;
				case 2:
					SectionClass = Settings->DoubleRail;
					break;
				case 3:
					SectionClass = Settings->RailSectionBis;
					break;
				case 4:
					SectionClass = Settings->RailSection;
					break;
				default:
					SectionClass = nullptr;
				}
				if (IsValid(SectionClass))
				{
					NewSection = GetWorld()->SpawnActor<ARailSection>(SectionClass);
					NewSection->SetActorRotation(Rotation);
					
					FVector Offset = FVector::ZeroVector;
					
					bool bIsBranche = false;
					if (Path.Direction == ERailJunctionDirection::Left)
					{
						Offset.Y = -SectionWidth;
						bIsBranche = true;
					}
					else if (Path.Direction == ERailJunctionDirection::Right)
					{
						Offset.Y = SectionWidth;
						bIsBranche = true;
					}
					
					NewSection->SetActorLocation(Path.LastSection->GetActorLocation() + LevelDirection * SectionLength + Offset);
					
					if (bIsBranche)
					{
						static_cast<ARailJunction*>(Path.LastSection)->ConnectNextSubModule(NewSection, Path.Direction);
					}
					else
					{
						NewSection->ConnectModules(Path.LastSection);
					}
					
					Path.NumSections++;
					Path.LastSection = NewSection;
					Path.Direction = ERailJunctionDirection::Front;
					
					RailSections.Add(NewSection);
				}
			}
		}
		
		for (TPair<FRailPath*, int32> Path : PathToAdd)
		{
			Path.Value == 1 ? RailPaths.Add(*Path.Key) : RailPaths.Insert(*Path.Key, 0); 
		}
	}
	
	return FirstSection;
}

ARailSection* URailSectionSubsystem::CreateSectionsLinear(int NumSections)
{
	const ULevelSectionsSettings* Settings = GetDefault<ULevelSectionsSettings>();
	
	FVector StartPosition = FVector::ZeroVector;
	FVector LevelDirection = FVector::ForwardVector;
	FRotator Rotation = LevelDirection.Rotation();
	
	FirstSection = nullptr;
	
	FirstSection = GetWorld()->SpawnActor<ARailSection>(Settings->RailSection);
	float SectionLength = FirstSection->GetSectionLength();
	float SectionWidth = FirstSection->GetSectionWidth();
	
	FirstSection->SetActorLocation(StartPosition);
	FirstSection->SetActorRotation(Rotation);
	
	RailSections.Add(FirstSection);
	
	RailPaths.Add({4, 1, FirstSection, true, ERailJunctionDirection::Front});
	
	ARailSection* NewSection = nullptr;
	TSubclassOf<ARailSection> SectionClass;
	ARailSection* LastSection = FirstSection;
	for (int i = 1; i < NumSections; ++i)
	{
		SectionClass = Settings->RailsSections[FMath::RandRange(0, Settings->RailsSections.Num() - 1)];
		NewSection = GetWorld()->SpawnActor<ARailSection>(SectionClass);
		NewSection->SetActorRotation(Rotation);
					
		NewSection->SetActorLocation(LastSection->GetActorLocation() + LevelDirection * SectionLength);
		NewSection->ConnectModules(LastSection);

		LastSection = NewSection;
		RailSections.Add(NewSection);
	}
	
	return FirstSection;
}