// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RailSection.generated.h"

class USplineMeshComponent;
class URailSectionsDataAsset;
class USplineComponent;

// ---------- STRUCTS ---------- \\

UENUM(BlueprintType, Category="Rails", meta=(Bitflags, UseEnumValuesAsMaskValuesInEditor="true"))
enum class ERailNodeConnection : uint8
{
	None = 0 UMETA(Hidden),
	Left = 1 << 0,
	Front = 1 << 1,
	Right = 1 << 2,
	HalfForward = 1 << 3,
	SmallForward = 1 << 4,
	WallRight = 1 << 5,
	WallLeft = 1 << 6
};
ENUM_CLASS_FLAGS(ERailNodeConnection)

USTRUCT(Blueprintable)
struct FRailModulePoint
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rails", 
		meta=(Bitmask, BitmaskEnum="/Script/CouchGameA3.ERailNodeConnection"))
	int32 Connections = static_cast<int32>(ERailNodeConnection::Front);
	
	TMap<ERailNodeConnection, TObjectPtr<USplineComponent>> Splines;
	TMap<ERailNodeConnection, FRailModulePoint*> Points; 
	FRailModulePoint* LeftPoint;
	FRailModulePoint* RightPoint;
	
	bool DoesConnectionsInclude(const ERailNodeConnection Connection);
};

USTRUCT(Blueprintable)
struct FRailModule
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails")
	TArray<FRailModulePoint> Points;
};

USTRUCT()
struct FRailSplineConnectionInfo
{
	GENERATED_BODY()
	
	int32 RailIndexChange;
	int32 Priority;
};

USTRUCT(Blueprintable)
struct FRailSectionData
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails")
	int32 NumRails = 4;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails")
	int32 NumModules = 10;
	
	FRailSectionData()
	{
		Modules.SetNum(NumRails);
		for (FRailModule& Module : Modules)
		{
			Module.Points.SetNum(NumModules);
		}
	}
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails")
	TArray<FRailModule> Modules;
};

// ---------- CLASS ---------- \\

UCLASS()
class COUCHGAMEA3_API ARailSection : public AActor
{
	GENERATED_BODY()
	
	// ---------- VARIABLES ---------- \\
	
protected:
	int32 NumRails = 4;
	int32 NumModules = 10;
	
	TMap<ERailNodeConnection, FRailSplineConnectionInfo> RailsIndexChanges = {
		{ERailNodeConnection::Left, {-1, 2}},
		{ERailNodeConnection::Front, {0, 1}},
		{ERailNodeConnection::Right, {1, 0}}
	}; 
	
	UPROPERTY(BlueprintReadOnly)
	TArray<FRailModule> Modules;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails")
	TObjectPtr<URailSectionsDataAsset> DataAsset;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails")
	FName NameOfSectionToUse;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rails")
	TObjectPtr<UStaticMesh> RailMesh;
	
	/**
	 * Width of the section in meters
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails", meta=(
		ForceUnits="m", ToolTip="The width to use when building the rails"
		))
	float WidthAllowed = 10;

	/**
	 * Length of the section in meters
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails", meta=(
		ForceUnits="m", ToolTip="The length to use when building modules"
		))
	float LengthAllowed = 15;
	
	// ----- Objects ----- \\
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails")
	TObjectPtr<USceneComponent> RailSplineContainer;
	
	UPROPERTY()
	TObjectPtr<ARailSection> NextRailSection;
	
	UPROPERTY(Transient)
	TArray<USplineMeshComponent*> SplinesMeshs;

	/**
	 * Keep trace of all splines in the modules
	 */
	UPROPERTY(Transient)
	TArray<USplineComponent*> AllSplines;
	
	// ---------- FUNCTIONS ---------- \\
	
	// ----- Built-in ----- \\
	
public:	
	ARailSection();
	virtual void OnConstruction(const FTransform& Transform) override;
	
	// ----- Editor ----- \\
	
#if WITH_EDITOR
	virtual void PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
	
	// ----- Splines ----- \\

public:
	/**
	 * Connect this module & the given module
	 * This module will come after the given module
	 */
	UFUNCTION(BlueprintCallable, Category="Rails")
	void ConnectModules(ARailSection* RailSection);
	
protected:
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category="Rails")
	void NormalizeModules();
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category="Rails")
	void CreateSplines();
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category="Rails")
	void BuildSplineMeshes();
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category="Rails")
	USplineComponent* CreateSplineComponent(FName ComponentName);
	
	// ----- Others ----- \\
	
public:
	/**
	* Get the length of this section in cm.
	*/ 
	UFUNCTION(Blueprintable, Category="Rails")
	float GetSectionLength() const;

	/**
	 * Get the next connected rail section
	 */
	UFUNCTION(BlueprintCallable, Category="Rails")
	ARailSection* GetNextRailSection();

	UFUNCTION(BlueprintCallable, Category="Rails")
	void GiveNextRailSection(ARailSection* RailSection);
	
	/**
	 * Get an array of pointers to the module's points. 
	 * @param ModuleIndex The index of the module in the list
	 */
	TArray<FRailModulePoint*> GetModulePoints(int ModuleIndex = 0);
};