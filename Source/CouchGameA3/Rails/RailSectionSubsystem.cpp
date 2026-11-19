// Fill out your copyright notice in the Description page of Project Settings.


#include "RailSectionSubsystem.h"
#include "LevelSectionsSettings.h"
#include "RailJunction.h"
#include "RailSection.h"
#include "RailMerge.h"
#include "Backend/LobbySubsystem.h"

// TODO:
// TRUC POUR DONNER LES SPLITS A SARAH
// LISTE DE NOMBRE DE RAIL DE GAUCHE -> DROITE

ARailSection* URailSectionSubsystem::CreateSections(int NumSections)
{
	NumPlayers = GetWorld()->GetGameInstance()->GetSubsystem<ULobbySubsystem>()->GetJoinedPlayerCount();
	
	for (int i = 0; i < NumPlayers; ++i)
	{
		PlayersToSection.Add(i, -1);
		PlayersRailIndex.Add(i, -1);
		PlayersToCamera.Add(i, -1);
	}
	
	const ULevelSectionsSettings* Settings = GetDefault<ULevelSectionsSettings>();
	
	USectionDataAsset* LoadedSection = Settings->SectionsData.LoadSynchronous();
	SectionsMap = LoadedSection->Sections;
	TArray<FSection> TempSections;
	SectionsMap.GenerateValueArray(TempSections);
	
	FVector StartPosition = FVector::ZeroVector;
	FVector LevelDirection = FVector::ForwardVector;
	FRotator Rotation = LevelDirection.Rotation();
	
	FirstSection = nullptr;
	
	FirstSection = GetWorld()->SpawnActor<ARailSection>(StartPosition, Rotation);
	FirstSection->GiveSectionData(TempSections[0]);
	FirstSection->SetupSection();
	
	float SectionLength = FirstSection->GetSectionLength();
	float SectionWidth = FirstSection->GetSectionWidth();
	
	RailSections.Add(FirstSection);
	FirstSection->SectionId = 1;
	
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
			
			if (i == 2 && Path.bIsMainPath)
			{
				FVector Location = Path.LastSection->GetActorLocation() + LevelDirection * SectionLength;
				ARailJunction* NewJunction = GetWorld()->SpawnActor<ARailJunction>(Settings->RailJunction, Location, Rotation);
				NewJunction->FetchSectionData();
				NewJunction->SetupSection();
				
				Path.LastSection->ConnectModules(NewJunction);
				
				TArray<int32> NumRails = NewJunction->GetRailsSeperation();
				Path.NumRails = NumRails[1];
				Path.LastSection = NewJunction;
				Path.Direction = ERailJunctionDirection::Front;
				
				RailSections.Add(NewJunction);
				NewJunction->SectionId = RailSections.Num();
				JunctionEvents.Add(NewJunction->SectionId, {1, 1, 2});
				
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
			else if (i == 4)
			{
				if (Path.bIsMainPath)
				{
					FVector Location = Path.LastSection->GetActorLocation() + LevelDirection * SectionLength;
					ARailMerge* NewMerge = GetWorld()->SpawnActor<ARailMerge>(Settings->RailMerge, Location, Rotation);
					NewMerge->FetchSectionData();
					NewMerge->SetupSection();
					
					Path.LastSection->ConnectModules(NewMerge);
					
					TArray<int32> NumRails = NewMerge->GetRailsSeperation();
					Path.LastSection = NewMerge;
					Path.Direction = ERailJunctionDirection::Front;
					RailSections.Add(NewMerge);
					NewMerge->SectionId = RailSections.Num();
					JunctionEvents.Add(NewMerge->SectionId, {4});
					
					if (NumRails[0] != 0)
					{
						FRailPath& LeftPath = RailPaths[PathIndex-1]; 
						Path.NumRails += LeftPath.NumRails;
						LeftPath.bIsPathFinished = true;
						
						NewMerge->ConnectSubModule(LeftPath.LastSection, ERailJunctionDirection::Left);
					}
					if (NumRails[2] != 0)
					{
						FRailPath& RightPath = RailPaths[PathIndex+1]; 
						Path.NumRails += RightPath.NumRails;
						RightPath.bIsPathFinished = true;
						
						NewMerge->ConnectSubModule(RightPath.LastSection, ERailJunctionDirection::Right);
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
					NewSection = GetWorld()->SpawnActor<ARailSection>(Location, Rotation);
					NewSection->GiveSectionData(TempSections[1]);
					NewSection->SetupSection();
					
					if (bIsBranche)
					{
						static_cast<ARailJunction*>(Path.LastSection)->ConnectSubModule(NewSection, Path.Direction);
					}
					else
					{
						Path.LastSection->ConnectModules(NewSection);
					}
					
					Path.NumSections++;
					Path.LastSection = NewSection;
					Path.Direction = ERailJunctionDirection::Front;
					
					RailSections.Add(NewSection);
					NewSection->SectionId = RailSections.Num();
				}
			}
		}
		
		for (TPair<FRailPath*, int32> Path : PathToAdd)
		{
			Path.Value == 1 ? RailPaths.Add(*Path.Key) : RailPaths.Insert(*Path.Key, 0); 
		}
		
		NumPaths = RailPaths.Num();
		for (int j = NumPaths-1; j >= 0; --j)
		{
			if (RailPaths[j].bIsPathFinished)
			{
				RailPaths.RemoveAt(j);
			}
		}
	}
	
	return FirstSection;
}

ARailSection* URailSectionSubsystem::CreateSectionsLinear(int NumSections)
{
	NumPlayers = GetWorld()->GetGameInstance()->GetSubsystem<ULobbySubsystem>()->GetJoinedPlayerCount();
	
	for (int i = 0; i < NumPlayers; ++i)
	{
		PlayersToSection.Add(i, -1);
		PlayersRailIndex.Add(i, -1);
		PlayersToCamera.Add(i, -1);
	}
	
	const ULevelSectionsSettings* Settings = GetDefault<ULevelSectionsSettings>();
	
	USectionDataAsset* LoadedSection = Settings->SectionsData.LoadSynchronous();
	SectionsMap = LoadedSection->Sections;
	TArray<FSection> TempSections;
	SectionsMap.GenerateValueArray(TempSections);
	
	FVector StartPosition = FVector::ZeroVector;
	FVector LevelDirection = FVector::ForwardVector;
	FRotator Rotation = LevelDirection.Rotation();
	
	FirstSection = nullptr;
	
	FirstSection = GetWorld()->SpawnActor<ARailSection>(
		//Settings->RailsSections[FMath::RandRange(0, Settings->RailsSections.Num() - 1)],
		StartPosition, Rotation);
	FirstSection->GiveSectionData(TempSections[0]);
	FirstSection->SetupSection();
	
	float SectionLength = FirstSection->GetSectionLength();
	float SectionWidth = FirstSection->GetSectionWidth();
	
	RailSections.Add(FirstSection);
	
	FirstSection->SectionId = 1;
	
	RailPaths.Add({4, 1, FirstSection, true, ERailJunctionDirection::Front});
	
	ARailSection* NewSection = nullptr;
	TSubclassOf<ARailSection> SectionClass = nullptr;
	ARailSection* LastSection = FirstSection;
	for (int i = 1; i < NumSections; ++i)
	{
		SectionClass = Settings->RailsSections[FMath::RandRange(0, Settings->RailsSections.Num() - 1)];
		FVector Location = LastSection->GetActorLocation() + LevelDirection * SectionLength;
		NewSection = GetWorld()->SpawnActor<ARailSection>(Location, Rotation);
		NewSection->GiveSectionData(TempSections[1]);
		NewSection->SetupSection();

		LastSection->ConnectModules(NewSection);

		LastSection = NewSection;
		RailSections.Add(NewSection);
		FirstSection->SectionId = RailSections.Num();
	}
	
	return FirstSection;
}

void URailSectionSubsystem::PlayerReachedNewPoint(int32 PlayerId, FRailModulePoint Point)
{
	if (!Point.SectionOwner)
	{
		UE_LOG(LogTemp, Error, TEXT("Section owner is null for player %d"), PlayerId);
		return;
	}
	
	int SectionId = Point.SectionOwner->SectionId;
	PlayersToSection[PlayerId] = SectionId;
	PlayersRailIndex[PlayerId] = Point.RailIndex;
	
	if (!JunctionEvents.Contains(SectionId))
	{
		return;
	}
	
	for (int i = 0; i < NumPlayers; ++i)
	{
		if (PlayersToSection[i] != SectionId)
		{
			return;
		}
		
		int RailIndex = PlayersRailIndex[PlayerId];
		for (int j = 0; j < JunctionEvents[SectionId].Num(); ++j)
		{
			if (RailIndex < JunctionEvents[SectionId][j])
			{
				PlayersToCamera[i] = j;
				break;
			}
		}
	}
	
	FJunctionInfos Info;
	Info.Rails = JunctionEvents[SectionId];
	Info.PlayersToCamera = PlayersToCamera;
	
	OnJunctionEvent.Broadcast(Info);
}