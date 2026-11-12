// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "RailSection.h"
#include "RailJunction.generated.h"

UENUM(BlueprintType, Category="Rails")
enum class ERailJunctionDirection : uint8
{
	Left,
	Right,
	Front UMETA(Hidden)
};

/**
 * 
 */
UCLASS()
class COUCHGAMEA3_API ARailJunction : public ARailSection
{
	GENERATED_BODY()
	
	// ---------- VARIABLES ---------- \\
	
protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails")
	TArray<TObjectPtr<USplineComponent>> JunctionsSplines; 
	
	TArray<FRailModulePoint*> RightPoints;
	TArray<FRailModulePoint*> LeftPoints;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails")
	TMap<int32, ERailJunctionDirection> RailsIndexSplitting;
	
	FRailModule LastLeftModule;
	FRailModule LastRightModule;
	
	int NumLeftSplit = 0;
	int NumRightSplit = 0;
	
	// ---------- FUNCTIONS ---------- \\
	
	// ----- Built-In ----- \\
	
public:
	ARailJunction();
	
	// ----- ARailSection ----- \\
	
protected:
	virtual void SetPointsPositions() override;
	virtual void PrepareArrays() override;
	virtual void CreateSplinePerConnection(FRailModulePoint& Point, TArray<ERailNodeConnection> Directions, int32 ModuleIndex, int32 RailIndex) override;
	virtual void CreateSplines() override;
	virtual void BuildSplineMeshes() override;
	
	// ----- Rails Junctions ----- \\
	
protected:
	virtual void CreateJunctionsSplines();
	virtual void FixFirstModuleRails();
	
public:
	virtual TArray<int32> GetRailsSeperation();
	virtual void ConnectNextSubModule(ARailSection* RailSection, ERailJunctionDirection Direction);
};
