// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "RailSectionSubsystem.generated.h"

class ARailSection;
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
	
	// ---------- FUNCTIONS ---------- \\
	
	/**
	 * Create a certain amount of sections
	 * @param NumSections Number of sections to generate
	 * @return The first section
	 */
	UFUNCTION(BlueprintCallable, Category="Rails")
	ARailSection* CreateSections(int NumSections = 50);
};