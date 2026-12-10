// Fill out your copyright notice in the Description page of Project Settings.


#include "RailSectionSubsystem.h"
#include "LevelSectionsSettings.h"
#include "RailSection.h"
#include "Backend/LobbySubsystem.h"
#include "TunnelActor.h"
#include "Backend/CouchUtilities.h"
#include "Backend/Subsystem/CameraSubsystem.h"
#include "GameFramework/PlayerPawn.h"

ARailSection* URailSectionSubsystem::CreateSectionsLinearPhases(FName LevelName)
{
	NumPlayers = GetWorld()->GetGameInstance()->GetSubsystem<ULobbySubsystem>()->GetJoinedPlayerCount();
	
	for (int i = 0; i < NumPlayers; ++i)
	{
		PlayersToSection.Add(i, -1);
		PlayersRailIndex.Add(i, -1);
		PlayersToCamera.Add(i, -1);
	}
	
	const ULevelSectionsSettings* Settings = GetDefault<ULevelSectionsSettings>();
	
	if (!Settings->Levels.Contains(LevelName))
	{
		COUCH_LOG_ERROR("Level name given is not in the map of all levels in the project settings.", true)
		return nullptr;
	}
	
	TArray<FPhaseInfo> Phases = Settings->Levels[LevelName].Phases;
	
	if (Phases.Num() <= 0)
	{
		UE_LOG(LogTemp, Error, TEXT("Phases setup is invalid. Please ensure that in the settings "
							  "there is more than 1 phase."))
		return nullptr;
	}
	
	TArray<TObjectPtr<USectionDataAsset>> SectionsData;
	
	int32 NumSections = 0;
	for (FPhaseInfo& Phase : Phases)
	{
		SectionsData.Add(Phase.SectionsData.LoadSynchronous());
		NumSections += Phase.Size;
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
	
	TMap<TSubclassOf<ATunnelActor>, float> CurrentPhaseTunnels;
	
	// Compute sections to place
	
	for (int SectionIndex = 0; SectionIndex < NumSections; ++SectionIndex)
	{
		if (SectionIndex >= SumSections && Phases.IsValidIndex(CurrentPhase))
		{
			SectionsData[CurrentPhase]->Sections.GenerateKeyArray(SectionsName);
			SumSections += Phases[CurrentPhase].Size;
			StartRailsToSectionName.Empty();
			FirstSectionOfPhase.Add(SectionIndex, CurrentPhase);
			CurrentPhaseTunnels = Phases[CurrentPhase].Tunnels;
			
			for (TPair<FName, FSection> Section : SectionsData[CurrentPhase]->Sections)
			{
				FString StartConnections = RailsExtremToString(Section.Value.IndexOfStartRails);
				if (!StartRailsToSectionName.Contains(StartConnections))
				{
					StartRailsToSectionName.Add(StartConnections);
				}
				StartRailsToSectionName[StartConnections].Add(Section.Key, Section.Value.RandomWeight);
			}
			
			CurrentPhase++;
		}
		
		FName SectionToUse;
		bool bHaveFoundSection = false;
		
		if (SectionsPairToUse.Num() > 0)
		{
			FString EndRails = RailsExtremToString(SectionsPairToUse[SectionsPairToUse.Num()-1].Value.IndexOfEndRails);
			if (StartRailsToSectionName.Contains(EndRails))
			{
				SectionToUse = GetRandomFromMap(StartRailsToSectionName[EndRails]);
				bHaveFoundSection = true;
			}
			else
			{
				COUCH_LOG_WARNING(FString::Printf(TEXT("No compatible sections found, EndRails: %s"), *EndRails), true)
			}
		}

		if (!bHaveFoundSection)
		{
			int RandomSectionIndex = FMath::RandRange(0, SectionsName.Num() - 1);
			
			if (!SectionsName.IsValidIndex(RandomSectionIndex))
			{
				UE_LOG(LogTemp, Error, TEXT("Section index is not valid, maybe the data is empty ?"))
				return nullptr;
			}
			
			SectionToUse = SectionsName[RandomSectionIndex];
		}

		COUCH_LOG_WARNING(FString::Printf(TEXT("Number %d: %s"), SectionIndex, *SectionToUse.ToString()), SHOW_SECTIONS_NAMES)
		
		SectionsPairToUse.Add({SectionToUse, SectionsData[CurrentPhase-1]->Sections[SectionToUse]});
		GeneratedLevel.Add(SectionToUse);
		
		if (SectionIndex % 2 == 0)
		{
			TunnelsToSpawn.Add(GetRandomFromMap(CurrentPhaseTunnels));
		}
	}
	
	// Build first sections & tunnels
	
	IndexOfNextSection = 0;
	for (int SectionIndex = 0; SectionIndex < NumSectionsLoaded; ++SectionIndex)
	{
		FVector Location = (CurrentLastSection ? CurrentLastSection->GetActorLocation() : StartRails) + LevelDirection * SectionLength;
		ARailSection* NewSection = GetWorld()->SpawnActor<ARailSection>(Location, Rotation);
		if (!SectionsPairToUse.IsValidIndex(SectionIndex))
		{
			continue;
		}
		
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
			
			if (!IsValid(Tunnel))
			{
				COUCH_LOG_ERROR("Tunnel spawned is not valid, continue loop", true);
				continue;
			}
			
			Tunnel->CreateShootables();
			TunnelQueue.Enqueue(Tunnel);
			LastTunnelLocation = TunnelLocation;
		}
		
		IndexOfNextSection++;
	}
	
	FirstSection = RailSectionsQueue.IsEmpty() ? nullptr : *RailSectionsQueue.Peek();
	return FirstSection;
}

void URailSectionSubsystem::PlayerReachedNewPoint(int32 PlayerId, FRailModulePoint Point, APlayerPawn* PlayerIn)
{
	CHECK_PTR(Point.SectionOwner);
	
	int SectionId = Point.SectionOwner->SectionId;
	
	if (PlayersToSection.Contains(PlayerId))
	{
		PlayersToSection[PlayerId] = SectionId;
	}
	if (PlayersRailIndex.Contains(PlayerId))
	{
		PlayersRailIndex[PlayerId] = Point.RailIndex;
	}
	Players.AddUnique(PlayerIn);
	
	CheckForSplitEvents(SectionId);
	UpdateSectionsActors(SectionId);
	
	CHECK_PTR(PlayerIn)
	
	if (!FirstSectionOfPhase.Contains(SectionId))
	{
		return;
	}
	
	for (APlayerPawn* Player : Players)
	{
		if (Player)
		{
			Player->SetPhaseSpeed(FirstSectionOfPhase[SectionId]);
		}
	}
	
	EnsureCameraSubsystem();
	
	CHECK_PTR(CameraSubsystem)
	
	CameraSubsystem->UpdateCamerasSpeed(SectionId);
}

void URailSectionSubsystem::UpdateSectionsActors(int32 SectionId)
{
	if (SectionsReached.Contains(SectionId) || !SectionsPairToUse.IsValidIndex(IndexOfNextSection))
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

void URailSectionSubsystem::EnsureCameraSubsystem()
{
	if (CameraSubsystem)
	{
		return;
	}
	
	CameraSubsystem = GetWorld()->GetGameInstance()->GetSubsystem<UCameraSubsystem>();
}

TArray<ARailSection*> URailSectionSubsystem::GetRailQueueAsArray()
{
	TArray<ARailSection*> Result;
	
	while (!RailSectionsQueue.IsEmpty())
	{
		ARailSection* Section;
		RailSectionsQueue.Dequeue(Section);
		Result.Add(Section);
	}
	
	int32 NumSection = Result.Num();
	for (int32 i = 0; i < NumSection; ++i)
	{
		RailSectionsQueue.Enqueue(Result[i]);
	}
	
	return Result;
}

USplineComponent* URailSectionSubsystem::GetSplineFromSplineMesh(int32 PlayerId, USplineMeshComponent* SplineMesh)
{
	if (!PlayersToSection.Contains(PlayerId))
	{
		COUCH_LOG_ERROR("Player id is not in the map PlayersToSection", true);
		return nullptr;
	}
	
	ARailSection* Section = FindSectionFromId(PlayersToSection[PlayerId]);
	
	CHECK_PTR_UOBJECT(Section, nullptr);
	
	return Section->GetSplineFromSplineMesh(SplineMesh, 1);
}

FRailModulePoint* URailSectionSubsystem::GetSplineStartModulePoint(int32 PlayerId, USplineComponent* Spline)
{
	if (!PlayersToSection.Contains(PlayerId))
	{
		COUCH_LOG_ERROR("Player id is not in the map PlayersToSection", true);
		return nullptr;
	}
	
	ARailSection* Section = FindSectionFromId(PlayersToSection[PlayerId]);
	
	CHECK_PTR_UOBJECT(Spline, nullptr);
	
	if (Spline->GetNumberOfSplinePoints() <= 0)
	{
		COUCH_LOG_ERROR("Spline have less than 1 point.", true);
		return nullptr;
	}
	
	// If player land on last module, point is owned by NextSection
	// A bit dirty fix but works
	FRailModulePoint* Result = Section->GetRailModulePointFromWorldPosition(Spline->GetLocationAtSplinePoint(0, ESplineCoordinateSpace::World));
	if (!Result && IsValid(Section->GetNextRailSection()))
	{
		return Section->GetNextRailSection()->GetRailModulePointFromWorldPosition(Spline->GetLocationAtSplinePoint(0, ESplineCoordinateSpace::World));
	}
	return Result;
}

ARailSection* URailSectionSubsystem::FindSectionFromId(int32 SectionId)
{
	TArray<ARailSection*> CurrentSections = GetRailQueueAsArray();
	for (ARailSection* Section : CurrentSections)
	{
		if (IsValid(Section) && Section->SectionId == SectionId)
		{
			return Section;
		}
	}
	
	return nullptr;
}

template<typename T>
T URailSectionSubsystem::GetRandomFromMap(TMap<T, float> InMap) const
{
	float TotalWeight = 0.0f;
	for (TPair<T, float> Pair : InMap)
	{
		TotalWeight += Pair.Value;
	}
	
	float RandomNumber = FMath::FRandRange(0, TotalWeight);
	
	float CurrentSum = 0.0f;
	T LastVal;
	for (TPair<T, float> Pair : InMap)
	{
		CurrentSum += Pair.Value;
		if (RandomNumber <= CurrentSum)
		{
			return Pair.Key;
		}
		
		LastVal = Pair.Key;
	}
	
	return LastVal;
}