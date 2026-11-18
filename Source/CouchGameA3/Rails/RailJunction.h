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
	TSoftObjectPtr<USectionDataAsset> SectionDataAsset;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails")
	FName SectionName;
	
	UPROPERTY(EditAnywhere, Transient, Category="Rails")
	bool bBuildSection;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails")
	TArray<TObjectPtr<USplineComponent>> JunctionsSplines; 
	
	TArray<FRailModulePoint*> RightPoints;
	TArray<FRailModulePoint*> LeftPoints;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails")
	TMap<int32, ERailJunctionDirection> RailsIndexSplitting;
	
	FRailModule LeftModule;
	FRailModule RightModule;
	
	int NumLeftSplit = 0;
	int NumRightSplit = 0;
	
	// ---------- FUNCTIONS ---------- \\
	
	// ----- Built-In ----- \\
	
public:
	ARailJunction();
	
	// ----- Editor ----- \\
	
#if WITH_EDITOR
	virtual void PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
	
	// ----- ARailSection ----- \\
	
protected:
	virtual void PrepareArrays() override;
	virtual void CreateSplines() override;
	virtual void BuildSplineMeshes() override;
	
	// ----- Rails Junctions ----- \\
	
protected:
	virtual void CreateJunctionsSplines();
	virtual void FixModule();
	
public:
	virtual bool FetchSectionData();
	virtual TArray<int32> GetRailsSeperation();
	virtual void ConnectSubModule(ARailSection* RailSection, ERailJunctionDirection Direction);
};
