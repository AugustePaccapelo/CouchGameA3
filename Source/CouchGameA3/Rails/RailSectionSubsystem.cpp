// Fill out your copyright notice in the Description page of Project Settings.


#include "RailSectionSubsystem.h"
#include "LevelSectionsSettings.h"
#include "RailJunction.h"
#include "RailSection.h"
#include "RailMerge.h"
#include "Backend/LobbySubsystem.h"
#include "TunnelActor.h"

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
	
	RailsOffset = Settings->RailsOffset;
	USectionDataAsset* LoadedSection = Settings->SectionsData.LoadSynchronous();
	SectionsMap = LoadedSection->Sections;
	TArray<FSection> TempSections;
	SectionsMap.GenerateValueArray(TempSections);
	
	StraightEmptyTunnel = Settings->StraightTunnels[0];
	
	FVector StartPosition = FVector::ZeroVector;
	LevelDirection = FVector::ForwardVector;
	FRotator Rotation = LevelDirection.Rotation();
	
	FirstSection = nullptr;
	
	FirstSection = GetWorld()->SpawnActor<ARailSection>(StartPosition + RailsOffset, Rotation);
	FirstSection->GiveSectionData(TempSections[0]);
	FirstSection->SetupSection();
	
	SectionLength = FirstSection->GetSectionLength();
	float SectionWidth = FirstSection->GetSectionWidth();
	
	RailSections.Add(FirstSection);
	FirstSection->SectionId = 1;
	
	RailPaths.Add({4, 1, FirstSection, true, ERailJunctionDirection::Front});
	
	ATunnelActor* Tunnel = GetWorld()->SpawnActor<ATunnelActor>(StraightEmptyTunnel ,StartPosition, Rotation);
	Tunnel->CreateShootables();
	Tunnels.Add(Tunnel);
	
	ARailSection* NewSection = nullptr;
	for (int i = 1; i < 20; ++i)
	{
		TArray<FRailPath> PathsToInsert;
		TArray<FRailPath> PathsToAppend;
		
		int NumPaths = RailPaths.Num();
		for (int PathIndex = 0; PathIndex < NumPaths; ++PathIndex)
		{
			FRailPath& Path = RailPaths[PathIndex];
			if (Path.bIsPathFinished)
			{
				continue;
			}
			
			if (i%2 == 0)
			{
				FVector Location = Path.LastSection->GetActorLocation() + LevelDirection * SectionLength - RailsOffset;
				Tunnel = GetWorld()->SpawnActor<ATunnelActor>(StraightEmptyTunnel, Location, Rotation);
				Tunnel->CreateShootables();
				Tunnels.Add(Tunnel);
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
					PathsToInsert.Add({
						NumRails[0], 1, NewJunction, false,
						ERailJunctionDirection::Left
					});
				}

				if (NumRails[2] != 0)
				{
					PathsToAppend.Add({
						NumRails[2], 1, NewJunction, false,
						ERailJunctionDirection::Right
					});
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
					JunctionEvents.Add(NewMerge->SectionId+1, {4});
					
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
		
		for (const FRailPath& Path : PathsToInsert)
		{
			RailPaths.Insert(Path, 0);
		}

		for (const FRailPath& Path : PathsToAppend)
		{
			RailPaths.Add(Path);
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
	
	RailsOffset = Settings->RailsOffset;
	StraightEmptyTunnel = Settings->StraightTunnels[0];
	
	FVector StartPosition = FVector::ZeroVector;
	LevelDirection = FVector::ForwardVector;
	FRotator Rotation = LevelDirection.Rotation();
	
	FirstSection = nullptr;
	
	FirstSection = GetWorld()->SpawnActor<ARailSection>(
		//Settings->RailsSections[FMath::RandRange(0, Settings->RailsSections.Num() - 1)],
		StartPosition + RailsOffset, Rotation);
	FirstSection->GiveSectionData(TempSections[0]);
	FirstSection->SetupSection();
	
	SectionLength = FirstSection->GetSectionLength();
	float SectionWidth = FirstSection->GetSectionWidth();
	
	RailSections.Add(FirstSection);
	
	FirstSection->SectionId = 1;
	
	RailPaths.Add({4, 1, FirstSection, true, ERailJunctionDirection::Front});
	
	ATunnelActor* Tunnel = GetWorld()->SpawnActor<ATunnelActor>(StraightEmptyTunnel ,StartPosition, Rotation);
	Tunnel->CreateShootables();
	Tunnels.Add(Tunnel);
	
	ARailSection* NewSection = nullptr;
	ARailSection* LastSection = FirstSection;
	for (int i = 1; i < NumSections; ++i)
	{
		FVector Location = LastSection->GetActorLocation() + LevelDirection * SectionLength;
		NewSection = GetWorld()->SpawnActor<ARailSection>(Location, Rotation);
		NewSection->GiveSectionData(TempSections[1]);
		NewSection->SetupSection();

		LastSection->ConnectModules(NewSection);

		LastSection = NewSection;
		RailSections.Add(NewSection);
		NewSection->SectionId = RailSections.Num();
		
		if (i%2 == 0)
		{
			FVector TunnelLocation = LastSection->GetActorLocation() - RailsOffset;
			Tunnel = GetWorld()->SpawnActor<ATunnelActor>(StraightEmptyTunnel, TunnelLocation, Rotation);
			Tunnel->CreateShootables();
			Tunnels.Add(Tunnel);
		}
	}
	
	return FirstSection;
}

ARailSection* URailSectionSubsystem::CreateSectionsLinearPhases(int NumSections)
{
	NumPlayers = GetWorld()->GetGameInstance()->GetSubsystem<ULobbySubsystem>()->GetJoinedPlayerCount();
	
	for (int i = 0; i < NumPlayers; ++i)
	{
		PlayersToSection.Add(i, -1);
		PlayersRailIndex.Add(i, -1);
		PlayersToCamera.Add(i, -1);
	}
	
	const ULevelSectionsSettings* Settings = GetDefault<ULevelSectionsSettings>();
	
	TArray<int32> PhaseSize = Settings->PhasesSizes;
	
	TArray<TObjectPtr<USectionDataAsset>> SectionsData;
	for (TSoftObjectPtr<USectionDataAsset> SoftData : Settings->PhasesSectionsData)
	{
		SectionsData.Add(SoftData.LoadSynchronous());
	}
	
	if (PhaseSize.Num() <= 0 || PhaseSize.Num() != SectionsData.Num())
	{
		UE_LOG(LogTemp, Error, TEXT("Phases setup is invalid. Please ensure that in the settings "
							  "there is more than 1 phase and all have a size and a data."))
		return nullptr;
	}
	
	RailsOffset = Settings->RailsOffset;
	StraightEmptyTunnel = Settings->StraightTunnels[0];
	
	SectionLength = Settings->SectionLength * 100;
	float SectionWidth = Settings->MaxSectionWidth * 100;
	
	int CurrentPhase = 0;
	TArray<FName> SectionsName;
	int SumSections = 0;
	
	FVector StartPosition = FVector::ZeroVector;
	LevelDirection = FVector::ForwardVector;
	FRotator Rotation = LevelDirection.Rotation();
	
	LastTunnelLocation = StartPosition - LevelDirection * SectionLength;
	FVector StartRails = StartPosition - LevelDirection * SectionLength + RailsOffset;
	
	for (int SectionIndex = 0; SectionIndex < NumSections; ++SectionIndex)
	{
		/*
		if (SectionIndex % 2 == 0)
		{
			FVector TunnelLocation = LastTunnelLocation - RailsOffset;
			ATunnelActor* Tunnel = GetWorld()->SpawnActor<ATunnelActor>(StraightEmptyTunnel, TunnelLocation, Rotation);
			Tunnel->CreateShootables();
			Tunnels.Add(Tunnel);
		}
		*/
		if (SectionIndex >= SumSections && PhaseSize.IsValidIndex(CurrentPhase))
		{
			SectionsData[CurrentPhase]->Sections.GenerateKeyArray(SectionsName);
			SumSections += PhaseSize[CurrentPhase];
			CurrentPhase++;
		}
		
		int RandomSectionIndex = FMath::RandRange(0, SectionsName.Num() - 1);
		
		if (!SectionsName.IsValidIndex(RandomSectionIndex))
		{
			UE_LOG(LogTemp, Error, TEXT("Section index is not valid, maybe the data is empty ?"))
			return nullptr;
		}
		
		FName SectionToUse = SectionsName[RandomSectionIndex];
		
		//SectionsMapToUse.Add(SectionToUse, SectionsData[CurrentPhase]->Sections[SectionToUse]);
		SectionsPairToUse.Add({SectionToUse, SectionsData[CurrentPhase-1]->Sections[SectionToUse]});
		GeneratedLevel.Add(SectionToUse);
	}
	
	IndexOfNextSection = 0;
	for (int SectionIndex = 0; SectionIndex < NumSectionsLoaded; ++SectionIndex)
	{
		FVector Location = (CurrentLastSection ? CurrentLastSection->GetActorLocation() : StartRails) + LevelDirection * SectionLength;
		ARailSection* NewSection = GetWorld()->SpawnActor<ARailSection>(Location, Rotation);
		NewSection->GiveSectionData(SectionsPairToUse[SectionIndex].Value);
		NewSection->SetupSection();
		
		if (CurrentLastSection)
		{
			CurrentLastSection->ConnectModules(NewSection);
		}
		
		RailSectionsQueue.Enqueue(NewSection);
		NewSection->SectionId = IndexOfNextSection;
		
		if (SectionIndex == 0 || SectionIndex == 1 || SectionIndex == 2)
		{
			SectionsReached.Add(IndexOfNextSection);
		}
		
		//SectionsGenerated.Add(IndexOfNextSection);
		CurrentLastSection = NewSection;
		IndexOfNextSection++;
		
		//if (SectionIndex % 2 == 0)
		{
			FVector TunnelLocation = LastTunnelLocation + LevelDirection * SectionLength;
			ATunnelActor* Tunnel = GetWorld()->SpawnActor<ATunnelActor>(StraightEmptyTunnel, TunnelLocation, Rotation);
			Tunnel->CreateShootables();
			TunnelQueue.Enqueue(Tunnel);
			LastTunnelLocation = TunnelLocation;
		}
	}
	
	FirstSection = RailSectionsQueue.IsEmpty() ? nullptr : *RailSectionsQueue.Peek();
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
	
	CheckForSplitEvents(SectionId);
	UpdateSectionsActors(SectionId);
}

void URailSectionSubsystem::UpdateSectionsActors(int32 SectionId)
{
	if (SectionsReached.Contains(SectionId))
	{
		return;
	}
	
	UE_LOG(LogTemp, Warning, TEXT("Move section"));
	ARailSection* SectionToMove;
	RailSectionsQueue.Dequeue(SectionToMove);
	SectionToMove->SetActorLocation(CurrentLastSection->GetActorLocation() + LevelDirection * SectionLength);
	//SectionToMove->GiveSectionData(SectionsMapToUse[GeneratedLevel[IndexOfNextSection]]);
	SectionToMove->GiveSectionData(SectionsPairToUse[IndexOfNextSection].Value);
	SectionToMove->SetupSection();
	
	CurrentLastSection->ConnectModules(SectionToMove);
	
	SectionToMove->SectionId = IndexOfNextSection;
	SectionsReached.Add(SectionId);
	CurrentLastSection = SectionToMove;
	RailSectionsQueue.Enqueue(SectionToMove);
	IndexOfNextSection++;

	TunnelCounter++;
	//if (TunnelCounter % 2 == 0)
	{
		TunnelCounter = 0;
		
		FVector TunnelLocation = LastTunnelLocation + LevelDirection * SectionLength;
		ATunnelActor* Tunnel = GetWorld()->SpawnActor<ATunnelActor>(StraightEmptyTunnel, TunnelLocation, LevelDirection.Rotation());
		Tunnel->CreateShootables();
		TunnelQueue.Enqueue(Tunnel);
		LastTunnelLocation = TunnelLocation;
		
		TunnelQueue.Dequeue(Tunnel);
		Tunnel->Destroy();
	}
}

void URailSectionSubsystem::CheckForSplitEvents(int32 SectionId)
{
	if (!JunctionEvents.Contains(SectionId) || EventsTriggered.Contains(SectionId))
	{
		return;
	}
	
	for (int LoopPlayerId = 0; LoopPlayerId < NumPlayers; ++LoopPlayerId)
	{
		if (PlayersToSection[LoopPlayerId] != SectionId)
		{
			return;
		}
		
		int RailIndex = PlayersRailIndex[LoopPlayerId];
		int Sum = 0;
		for (int i = 0; i < JunctionEvents[SectionId].Num(); ++i)
		{
			Sum += JunctionEvents[SectionId][i];
			
			if (RailIndex < Sum)
			{
				PlayersToCamera[LoopPlayerId] = i;
				break;
			}
		}
	}
	
	FJunctionInfos Info;
	Info.Rails = JunctionEvents[SectionId];
	Info.PlayersToCamera = PlayersToCamera;
	
	for (int i = 0; i < NumPlayers; ++i)
	{
		PlayersToCamera[i] = -1;
		PlayersRailIndex[i] = -1;
		PlayersToSection[i] = -1;
	}
	
	EventsTriggered.Add(SectionId);
	OnJunctionEvent.Broadcast(Info);
}