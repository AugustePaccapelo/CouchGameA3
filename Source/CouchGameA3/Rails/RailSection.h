// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RailSection.generated.h"

class ARailSection;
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
	WallLeft = 1 << 6,
	Splitting = 1 << 7 UMETA(Hidden)
};
ENUM_CLASS_FLAGS(ERailNodeConnection)

USTRUCT(Blueprintable)
struct FRailModulePoint
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Transient, Category="Rails", 
		meta=(Bitmask, BitmaskEnum="/Script/CouchGameA3.ERailNodeConnection"))
	int32 Connections = static_cast<int32>(ERailNodeConnection::Front);
	
	int32 NumEnumValues = 8;
	
	TMap<ERailNodeConnection, TObjectPtr<USplineComponent>> Splines;
	TMap<ERailNodeConnection, FRailModulePoint*> Points; 
	
	TObjectPtr<FRailModulePoint> NextPoint;
	TObjectPtr<FRailModulePoint> LeftPoint;
	TObjectPtr<FRailModulePoint> RightPoint;
	
	UPROPERTY(BlueprintReadOnly, Category="Rails")
	FVector PointPosition = FVector::ZeroVector;
	UPROPERTY()
	TObjectPtr<ARailSection> SectionOwner;
	
	bool DoesConnectionsInclude(const ERailNodeConnection Connection) const;
	TArray<ERailNodeConnection> GetConnectionsAsArray(TArray<ERailNodeConnection> Filter, bool bFilterAsWhiteList = true) const;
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
		Modules.SetNum(NumModules);
		for (FRailModule& Module : Modules)
		{
			Module.Points.SetNum(NumRails);
		}
	}
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails", Meta = (IgnoreForMemberInitializationTest))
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
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails")
	TObjectPtr<USceneComponent> RootSceneComp;
	
	UPROPERTY(BlueprintReadOnly, Category="Rails")
	TArray<FRailModule> Modules;
	
	UPROPERTY(BlueprintReadOnly, Category="Rails")
	TArray<FVector> LastPointsPos;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails")
	TSoftObjectPtr<URailSectionsDataAsset> DataAsset;
	UPROPERTY(BlueprintReadOnly, Category="Rails")
	TObjectPtr<URailSectionsDataAsset> DataLoaded;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails")
	FName NameOfSectionToUse;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails")
	TObjectPtr<UStaticMesh> RailMesh;
	
	/**
	 * The width of the section in meters
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails", meta=(
		ForceUnits="m", ToolTip="The width of a section"
		))
	float SectionWidth = 50;

	/**
	 * Spacing of rails in meters
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails", meta=(
		ForceUnits="m", ToolTip="The width between the rails", ClampMin=0.01f
		))
	float RailsSpacingDistance = 3;
	
	/**
	 * Length of the section in meters
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails", meta=(
		ForceUnits="m", ToolTip="The length to use when building modules", ClampMin=0.01f
		))
	float LengthAllowed = 100;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails", meta=(
		ToolTip="Adjust the tangent for the curving of the splines"
		))
	FVector SplineTangent = {1000, 0, 0};
	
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
	virtual void BeginPlay() override;
	
	// ----- Editor ----- \\
	
#if WITH_EDITOR
	virtual void PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
	
	// ----- Splines ----- \\

public:
	/**
	 * Connect this module & the given module
	 * The given section will come after this section
	 */
	UFUNCTION(BlueprintCallable, Category="Rails")
	void ConnectModules(ARailSection* RailSection);
	
protected:
	void NormalizeModules();
	
	virtual bool TryFetchData();
	virtual void PrepareArrays();
	
	virtual void SetSplinePointValues(const FVector StartPos, const FVector EndPos, USplineComponent* Spline);
	virtual void CreateSplinePerConnection(FRailModulePoint& Point, TArray<ERailNodeConnection> Directions, int32 ModuleIndex, int32 RailIndex);
	
	virtual void CreateSplines();
	virtual USplineComponent* CreateSplineComponent(FName ComponentName);
	
	virtual void SetPointsPositions();
	virtual void ClearOldSplineMesh();
	virtual void BuildMeshForSpline(USplineComponent* Spline);
	virtual void BuildSplineMeshes();
	
	// ----- Others ----- \\
	
public:
	/**
	* Get the length of this section in cm.
	*/ 
	UFUNCTION(BlueprintCallable, Category="Rails")
	float GetSectionLength() const;

	UFUNCTION()
	float GetSectionWidth() const;
	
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
	
	virtual void SetupSection();
};