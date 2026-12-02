// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "RailJunction.h"
#include "Subsystems/WorldSubsystem.h"
#include "RailSectionSubsystem.generated.h"

class ATunnelActor;
class ARailSection;

USTRUCT(Blueprintable)
struct FRailPath
{
	GENERATED_BODY()
	
	int32 NumRails = 0;
	int32 NumSections = 0;
	UPROPERTY()
	TObjectPtr<ARailSection> LastSection = nullptr;
	bool bIsMainPath = false;
	ERailJunctionDirection Direction = ERailJunctionDirection::Front;
	bool bIsPathFinished = false;
};

USTRUCT(Blueprintable, BlueprintType)
struct FJunctionInfos
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadWrite, Category="Rails")
	TArray<int32> Rails;
	
	// Camera 0 far left and max 3 far right
	UPROPERTY(BlueprintReadWrite, Category="Rails")
	TMap<int32, int32> PlayersToCamera;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnJunctionEvent, FJunctionInfos, SplitInfos);

/**
 * 
 */
UCLASS()
class COUCHGAMEA3_API URailSectionSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()
	
	// ---------- VARIABLES ---------- \\
	
public:
	UPROPERTY(BlueprintAssignable, Category = "Events") 
	FOnJunctionEvent OnJunctionEvent; 
	
	UPROPERTY(BlueprintReadOnly, Category="Rails")
	TArray<TObjectPtr<ARailSection>> RailSections;
	
	TQueue<ARailSection*> RailSectionsQueue;
	
	UPROPERTY(BlueprintReadOnly, Category="Rails")
	TArray<FRailPath> RailPaths;
	
	UPROPERTY(BlueprintReadOnly, Category="Rails")
	TObjectPtr<ARailSection> FirstSection;
	
	UPROPERTY()
	TSubclassOf<ATunnelActor> StraightEmptyTunnel;
	
	TArray<TObjectPtr<ATunnelActor>> Tunnels;
	TQueue<ATunnelActor*> TunnelQueue;
	
	FVector RailsOffset;
	
	UPROPERTY()
	TMap<FName, FSection> SectionsMap;
	
	TMap<int32, int32> PlayersToSection;
	TMap<int32, int32> PlayersToCamera;
	TMap<int32, int32> PlayersRailIndex;
	
	// Key : Section id
	// Value : Array of number of rails 
	TMap<int32, TArray<int32>> JunctionEvents;
	TSet<int32> EventsTriggered;
	
	int32 NumPlayers;
	
	int32 NumSectionsLoaded = 6;
	FVector LastTunnelLocation;
	
	TMap<FName, FSection> SectionsMapToUse;
	TArray<TPair<FName, FSection>> SectionsPairToUse;
	TArray<FName> GeneratedLevel;
	int32 IndexOfNextSection;
	
	float SectionLength;
	FVector LevelDirection;
	
	TSet<int32> SectionsReached;
	
	UPROPERTY()
	TObjectPtr<ARailSection> CurrentLastSection = nullptr;
	
	int32 TunnelCounter = 0;
	
	// ---------- FUNCTIONS ---------- \\
	
	/**
	 * Create a certain amount of sections
	 * @param NumSections Number of sections to generate
	 * @return The first section
	 */
	UFUNCTION(BlueprintCallable, Category="Rails")
	ARailSection* CreateSections(int NumSections = 40);
	
	UFUNCTION(BlueprintCallable, Category="Rails")
	ARailSection* CreateSectionsLinear(int NumSections = 40);
	
	UFUNCTION(BlueprintCallable, Category="Rails")
	ARailSection* CreateSectionsLinearPhases(int NumSections = 40);
	
	virtual void PlayerReachedNewPoint(int32 PlayerId, FRailModulePoint Point);
	virtual void CheckForSplitEvents(int32 SectionId);
	virtual void UpdateSectionsActors(int32 SectionId);
};