// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Rails/RailSection.h"
#include "Components/SphereComponent.h"
#include "RailModulePointComponent.generated.h"

/**
 * 
 */
UCLASS()
class RAILTOOL_API URailModulePointComponent : public USphereComponent
{
	GENERATED_BODY()
	
	// ---------- VARIABLES ---------- \\
	
protected:
	bool bIsCurrentlyUsed = true;
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Transient)
	FRailModulePoint Infos;
	
	// ---------- FUNCTIONS ---------- \\
	
	// ----- Built-In ----- \\
	
public:
	URailModulePointComponent();
	
	// ----- Others ----- \\
	
	virtual void SetIsUsed(bool bIsUsed);
	
protected:
	virtual void SetUsed();
	virtual void SetUnused();
};
