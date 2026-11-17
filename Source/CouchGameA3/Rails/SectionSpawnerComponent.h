// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/SphereComponent.h"
#include "SectionSpawnerComponent.generated.h"

/**
 * 
 */
UCLASS()
class COUCHGAMEA3_API USectionSpawnerComponent : public USphereComponent
{
	GENERATED_BODY()

	// ---------- VARIABLES ---------- \\
	
public:
	TSubclassOf<AActor> ActorClassToSpawn;
	
	// ---------- FUNCTIONS ---------- \\
	
public:
	USectionSpawnerComponent();
};