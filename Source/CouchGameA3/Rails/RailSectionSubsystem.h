// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "RailJunction.h"
#include "Subsystems/WorldSubsystem.h"
#include "RailSectionSubsystem.generated.h"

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

/**
 * 
 */
UCLASS()
class COUCHGAMEA3_API URailSectionSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()
	
	// ---------- VARIABLES ---------- \\
	
public:
	UPROPERTY(BlueprintReadOnly, Category="Rails")
	TArray<TObjectPtr<ARailSection>> RailSections;
	
	UPROPERTY(BlueprintReadOnly, Category="Rails")
	TArray<FRailPath> RailPaths;
	
	UPROPERTY(BlueprintReadOnly, Category="Rails")
	TObjectPtr<ARailSection> FirstSection;
	
	UPROPERTY()
	TMap<FName, FSection> SectionsMap;
	
	// ---------- FUNCTIONS ---------- \\
	
	/**
	 * Create a certain amount of sections
	 * @param NumSections Number of sections to generate
	 * @return The first section
	 */
	UFUNCTION(BlueprintCallable, Category="Rails")
	ARailSection* CreateSections(int NumSections = 50);
	
	UFUNCTION(BlueprintCallable, Category="Rails")
	ARailSection* CreateSectionsLinear(int NumSections = 50);
};