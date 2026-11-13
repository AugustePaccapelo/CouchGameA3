// Fill out your copyright notice in the Description page of Project Settings.


#include "RailSectionSubsystem.h"
#include "LevelSectionsSettings.h"
#include "RailJunction.h"
#include "RailSection.h"
#include "RailMerge.h"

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
		
		int NumPaths = RailPaths.Num();
		for (int PathIndex = 0; PathIndex < NumPaths; ++PathIndex)
		{
			FRailPath& Path = RailPaths[PathIndex];
			if (Path.bIsPathFinished)
			{
				continue;
			}
			
			if (i == 5 && Path.bIsMainPath)
			{
				FVector Location = Path.LastSection->GetActorLocation() + LevelDirection * SectionLength;
				ARailJunction* NewJunction = GetWorld()->SpawnActor<ARailJunction>(Settings->RailJunction, Location, Rotation);
				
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
			else if (i == 10)
			{
				if (Path.bIsMainPath)
				{
					FVector Location = Path.LastSection->GetActorLocation() + LevelDirection * SectionLength;
					ARailMerge* NewJunction = GetWorld()->SpawnActor<ARailMerge>(Settings->RailMerge, Location, Rotation);
				
					TArray<int32> NumRails = NewJunction->GetRailsSeperation();
					//Path.NumRails = NumRails[1];
					Path.LastSection = NewJunction;
					Path.Direction = ERailJunctionDirection::Front;
				
					if (NumRails[0] != 0)
					{
						/*
						TempPaths.Add({
						NumRails[0], 1, NewJunction, false, ERailJunctionDirection::Left
						});
						PathToAdd.Add(&TempPaths.Last(), -1);
						*/
						FRailPath& LeftPath = RailPaths[PathIndex-1]; 
						Path.NumRails += LeftPath.NumRails;
						LeftPath.bIsPathFinished = true;
						NewJunction->ConnectSubModule(LeftPath.LastSection, ERailJunctionDirection::Left);
					}
					if (NumRails[2] != 0)
					{
						/*
						TempPaths.Add({
						NumRails[2], 1, NewJunction, false, ERailJunctionDirection::Right
						});
						PathToAdd.Add(&TempPaths.Last(), 1);
						*/
						
						FRailPath& RightPath = RailPaths[PathIndex+1]; 
						Path.NumRails += RightPath.NumRails;
						RightPath.bIsPathFinished = true;
						NewJunction->ConnectSubModule(RightPath.LastSection, ERailJunctionDirection::Right);
					}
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
					
					FVector Location = Path.LastSection->GetActorLocation() + LevelDirection * SectionLength + Offset;
					NewSection = GetWorld()->SpawnActor<ARailSection>(SectionClass, Location, Rotation);
					
					if (bIsBranche)
					{
						static_cast<ARailJunction*>(Path.LastSection)->ConnectSubModule(NewSection, Path.Direction);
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
	
	FirstSection = GetWorld()->SpawnActor<ARailSection>(
		Settings->RailsSections[FMath::RandRange(0, Settings->RailsSections.Num() - 1)],
		StartPosition, Rotation);
	FirstSection->SetupSection();
	
	float SectionLength = FirstSection->GetSectionLength();
	float SectionWidth = FirstSection->GetSectionWidth();
	
	RailSections.Add(FirstSection);
	
	RailPaths.Add({4, 1, FirstSection, true, ERailJunctionDirection::Front});
	
	ARailSection* NewSection = nullptr;
	TSubclassOf<ARailSection> SectionClass = nullptr;
	ARailSection* LastSection = FirstSection;
	for (int i = 1; i < NumSections; ++i)
	{
		SectionClass = Settings->RailsSections[FMath::RandRange(0, Settings->RailsSections.Num() - 1)];
		FVector Location = LastSection->GetActorLocation() + LevelDirection * SectionLength;
		NewSection = GetWorld()->SpawnActor<ARailSection>(SectionClass, Location, Rotation);
		NewSection->SetupSection();

		NewSection->ConnectModules(LastSection);

		LastSection = NewSection;
		RailSections.Add(NewSection);
	}
	
	return FirstSection;
}