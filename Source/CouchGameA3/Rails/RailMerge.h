// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "RailJunction.h"
#include "Rails/RailJunction.h"
#include "RailMerge.generated.h"

/**
 * 
 */
UCLASS()
class COUCHGAMEA3_API ARailMerge : public ARailJunction
{
	GENERATED_BODY()
	
	// ---------- FUNCTIONS ---------- \\
	
	// ----- ARailSection ----- \\
	
protected:
	virtual void CreateSplines() override;
	
	// ----- ARailJunction ----- \\
	
protected:
	virtual void CreateJunctionsSplines() override;
	virtual void FixModule() override;
	
public:
	virtual void ConnectSubModule(ARailSection* RailSection, ERailJunctionDirection Direction);
};
