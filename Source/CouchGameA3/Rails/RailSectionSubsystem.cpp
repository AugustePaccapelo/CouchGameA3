// Fill out your copyright notice in the Description page of Project Settings.


#include "RailSectionSubsystem.h"
#include "LevelSectionsSettings.h"
#include "RailJunction.h"
#include "RailSection.h"
#include "RailMerge.h"
#include "Backend/LobbySubsystem.h"
#include "TunnelActor.h"

ARailSection* URailSectionSubsystem::CreateSectionsLinearPhases()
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
	
	int32 NumSections = 0;
	for (int32 NumSectionInPhase : Settings->PhasesSizes)
	{
		NumSections += NumSectionInPhase;
	}
	
	RailsOffset = Settings->RailsOffset;
	
	SectionLength = Settings->SectionLength * 100;
	float SectionWidth = Settings->MaxSectionWidth * 100;
	TunnelLength = SectionLength * 2;
	
	int CurrentPhase = 0;
	TArray<FName> SectionsName;
	int SumSections = 0;
	
	FVector StartPosition = FVector::ZeroVector;
	LevelDirection = FVector::ForwardVector;
	FRotator Rotation = LevelDirection.Rotation();
	
	LastTunnelLocation = StartPosition - LevelDirection * SectionLength * 2;
	FVector StartRails = StartPosition - LevelDirection * SectionLength + RailsOffset;
	
	for (int SectionIndex = 0; SectionIndex < NumSections; ++SectionIndex)
	{
		if (SectionIndex >= SumSections && PhaseSize.IsValidIndex(CurrentPhase))
		{
			SectionsData[CurrentPhase]->Sections.GenerateKeyArray(SectionsName);
			SumSections += PhaseSize[CurrentPhase];
			StartRailsToSectionName.Empty();
			
			for (TPair<FName, FSection> Section : SectionsData[CurrentPhase]->Sections)
			{
				FString StartConnections = RailsExtremToString(Section.Value.IndexOfStartRails);
				if (StartRailsToSectionName.Contains(StartConnections))
				{
					StartRailsToSectionName[StartConnections].Add(Section.Key);
				}
				else
				{
					StartRailsToSectionName.Add(StartConnections, {Section.Key});
				}
			}
			
			CurrentPhase++;
		}
		
		int RandomSectionIndex = 0;
		
		if (SectionsPairToUse.Num() > 0)
		{
			FString EndRails = RailsExtremToString(SectionsPairToUse[SectionsPairToUse.Num()-1].Value.IndexOfEndRails);
			
			if (StartRailsToSectionName.Contains(EndRails))
			{
				TArray<FName>PossibleSections = StartRailsToSectionName[EndRails];
				
				int32 RandomSectionCompatible = FMath::RandRange(0, PossibleSections.Num() - 1);
				
				RandomSectionIndex = SectionsName.IndexOfByKey(PossibleSections[RandomSectionCompatible]);
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("Pair not empty but starts doesn't contain end rails"))
			}
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("First section"))
			RandomSectionIndex = FMath::RandRange(0, SectionsName.Num() - 1);
		}
		
		if (!SectionsName.IsValidIndex(RandomSectionIndex))
		{
			UE_LOG(LogTemp, Error, TEXT("Section index is not valid, maybe the data is empty ?"))
			return nullptr;
		}
		
		FName SectionToUse = SectionsName[RandomSectionIndex];
		
		SectionsPairToUse.Add({SectionToUse, SectionsData[CurrentPhase-1]->Sections[SectionToUse]});
		GeneratedLevel.Add(SectionToUse);
		
		if (SectionIndex % 2 == 0)
		{
			int RandomTunnelIndex = FMath::RandRange(0, Settings->StraightTunnels.Num() - 1);

			TunnelsToSpawn.Add(Settings->StraightTunnels[RandomTunnelIndex]);
		}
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
		
		CurrentLastSection = NewSection;
		
		if (IndexOfNextSection % 2 == 0)
		{
			FVector TunnelLocation = LastTunnelLocation + LevelDirection * TunnelLength;
			ATunnelActor* Tunnel = GetWorld()->SpawnActor<ATunnelActor>(TunnelsToSpawn[IndexOfNextSection/2], TunnelLocation, Rotation);
			Tunnel->CreateShootables();
			TunnelQueue.Enqueue(Tunnel);
			LastTunnelLocation = TunnelLocation;
		}
		
		IndexOfNextSection++;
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
	
	ARailSection* SectionToMove;
	RailSectionsQueue.Dequeue(SectionToMove);
	SectionToMove->SetActorLocation(CurrentLastSection->GetActorLocation() + LevelDirection * SectionLength);
	SectionToMove->GiveSectionData(SectionsPairToUse[IndexOfNextSection].Value);
	SectionToMove->SetupSection();
	
	CurrentLastSection->ConnectModules(SectionToMove);
	
	SectionToMove->SectionId = IndexOfNextSection;
	SectionsReached.Add(SectionId);
	CurrentLastSection = SectionToMove;
	RailSectionsQueue.Enqueue(SectionToMove);
	
	if (IndexOfNextSection % 2 == 0)
	{
		FVector TunnelLocation = LastTunnelLocation + LevelDirection * TunnelLength;
		ATunnelActor* Tunnel = GetWorld()->SpawnActor<ATunnelActor>(TunnelsToSpawn[IndexOfNextSection/2], TunnelLocation, LevelDirection.Rotation());
		Tunnel->CreateShootables();
		TunnelQueue.Enqueue(Tunnel);
		LastTunnelLocation = TunnelLocation;
		
		TunnelQueue.Dequeue(Tunnel);
		Tunnel->Destroy();
	}
	
	
	
	IndexOfNextSection++;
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

FString URailSectionSubsystem::RailsExtremToString(TArray<int32> Connections)
{
	FString Result;
	for (int32 i = 0; i < Connections.Num(); ++i)
	{
		if (i > 0)
		{
			Result += TEXT("_");
		}

		Result += FString::Printf(TEXT("%d"), Connections[i]);
	}
	return Result;
}