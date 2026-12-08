// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "RailJunction.h"
#include "Subsystems/WorldSubsystem.h"
#include "RailSectionSubsystem.generated.h"

#define SHOW_SECTIONS_NAMES true

class UCameraSubsystem;
class APlayerPawn;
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
	
	TQueue<ARailSection*> RailSectionsQueue;
	
	UPROPERTY(BlueprintReadOnly, Category="Rails")
	TObjectPtr<ARailSection> FirstSection;
	
	TArray<TSubclassOf<ATunnelActor>> TunnelsToSpawn;
	
	TArray<TObjectPtr<ATunnelActor>> Tunnels;
	TQueue<ATunnelActor*> TunnelQueue;
	
	FVector RailsOffset;
	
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
	
	TArray<TPair<FName, FSection>> SectionsPairToUse;
	TArray<FName> GeneratedLevel;
	int32 IndexOfNextSection;
	
	float SectionLength;
	FVector LevelDirection;
	float TunnelLength;
	
	TSet<int32> SectionsReached;
	
	UPROPERTY()
	TObjectPtr<ARailSection> CurrentLastSection = nullptr;
	
	TMap<FString, TMap<FName, float>> StartRailsToSectionName;
	
	TMap<int32, int32> FirstSectionOfPhase;
	UPROPERTY()
	TArray<APlayerPawn*> Players;
	
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UCameraSubsystem> CameraSubsystem;
	
	// ---------- FUNCTIONS ---------- \\
	
	UFUNCTION(BlueprintCallable, Category="Rails")
	ARailSection* CreateSectionsLinearPhases(FName LevelName);
	
	virtual void PlayerReachedNewPoint(int32 PlayerId, FRailModulePoint Point, APlayerPawn* PlayerIn);
	virtual void CheckForSplitEvents(int32 SectionId);
	virtual void UpdateSectionsActors(int32 SectionId);
	
	static FString RailsExtremToString(TArray<int32> Connections);
	
	UFUNCTION(BlueprintCallable)
	virtual void EnsureCameraSubsystem();
	
	UFUNCTION(BlueprintCallable)
	virtual TArray<ARailSection*> GetRailQueueAsArray();
	
	UFUNCTION(BlueprintCallable)
	virtual USplineComponent* GetSplineFromSplineMesh(int32 PlayerId, USplineMeshComponent* SplineMesh);
	virtual FRailModulePoint* GetSplineStartModulePoint(int32 PlayerId, USplineComponent* Spline);
	UFUNCTION(BlueprintCallable)
	virtual ARailSection* FindSectionFromId(int32 SectionId);
	
	template<typename T>
	UFUNCTION(BlueprintCallable)
	T GetRandomFromMap(TMap<T, float> InMap) const;
};