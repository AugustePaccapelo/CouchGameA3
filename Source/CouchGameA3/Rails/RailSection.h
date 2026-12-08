// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Data/SectionDataAsset.h"
#include "GameFramework/Actor.h"
#include "RailSection.generated.h"

class URailModulePointComponent;

namespace ESplineMeshAxis
{
	enum Type : int;
}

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

UENUM(BlueprintType, Category="Rails")
enum class ERailJunctionDirection : uint8
{
	Left,
	Right,
	Front UMETA(Hidden)
};

USTRUCT(Blueprintable)
struct COUCHGAMEA3_API FRailModulePoint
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
	
	ERailJunctionDirection Direction = ERailJunctionDirection::Front;
	int32 RailIndex;
	
	UPROPERTY(BlueprintReadOnly, Category="Rails")
	FVector PointPosition = FVector::ZeroVector;
	UPROPERTY()
	TObjectPtr<ARailSection> SectionOwner;
	
	bool DoesConnectionsInclude(const ERailNodeConnection Connection) const;
	TArray<ERailNodeConnection> GetConnectionsAsArray(TArray<ERailNodeConnection> Filter, bool bFilterAsWhiteList = true) const;
	ERailNodeConnection FindConnectionOfSpline(USplineComponent* Spline);
	FVector GetWorldPosition() const;
};

USTRUCT(Blueprintable)
struct FRailModule
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails")
	TArray<FRailModulePoint> Points;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails")
	TArray<int32> StartRails;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails")
	TArray<int32> EndRails;
};

USTRUCT()
struct FRailSplineConnectionInfo
{
	GENERATED_BODY()
	
	int32 RailIndexChange;
	int32 Priority;
};

// Probably not used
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
	
public:
	FSection SectionData;
	int32 SectionId;
	
protected:
	TMap<ERailNodeConnection, FRailSplineConnectionInfo> RailsIndexChanges = {
		{ERailNodeConnection::Left, {-1, 2}},
		{ERailNodeConnection::Front, {0, 1}},
		{ERailNodeConnection::Right, {1, 0}}
	};
	TMap<ERailNodeConnection, FVector> ConnectionsRatios {
		{ERailNodeConnection::HalfForward, {0.5f, 1, 1}},
		{ERailNodeConnection::SmallForward, {0.25f, 1, 1}},
	};
	
	// ----- Objects ----- \\
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<USceneComponent> RootSceneComp;
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<USceneComponent> SplinesContainer;
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<USceneComponent> SplinesMeshContainer;
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<USceneComponent> WallsContainer;
	
	UPROPERTY(BlueprintReadOnly, Category="Rails")
	TArray<FRailModule> Modules;
	UPROPERTY(BlueprintReadOnly, Category="Rails")
	TArray<FVector> LastPointsPos;
	
	UPROPERTY()
	TObjectPtr<UStaticMesh> RailMesh;
	UPROPERTY()
	TObjectPtr<UStaticMesh> StartRailMesh;
	float MeshLength;
	UPROPERTY()
	TEnumAsByte<ESplineMeshAxis::Type> RailMeshAxis;
	UPROPERTY()
	TObjectPtr<UStaticMesh> WallMesh;
	TEnumAsByte<ECollisionChannel> RailChannel;
	TEnumAsByte<ECollisionChannel> RailWallChannel;
	
	UPROPERTY(BlueprintReadOnly)
	float SectionLength;
	UPROPERTY(BlueprintReadOnly)
	float MaxSectionWidth;
	UPROPERTY(BlueprintReadOnly)
	float BaseRailSpacing;
	
	int32 NumModules;
	int32 NumRails;
	
	int32 MaxNumRails = 4;
	int32 MaxNumModules = 10;
	
	UPROPERTY()
	TObjectPtr<ARailSection> NextRailSection;
	UPROPERTY()
	TObjectPtr<ARailSection> PreviousRailSection;
	
	UPROPERTY(Transient)
	TArray<USplineMeshComponent*> SplinesMeshs;
	UPROPERTY(Transient)
	TArray<UStaticMeshComponent*> StartRailsMesh;
	FVector StartRailOffset;
	bool bIsFirstModuleStartBuild;
	
	UPROPERTY(Transient)
	TMap<USplineMeshComponent*, USplineComponent*> MeshToSplines;
	/**
	 * Keep trace of all splines in the modules
	 */
	UPROPERTY(Transient)
	TArray<USplineComponent*> AllSplines;
	UPROPERTY()
	TArray<UStaticMeshComponent*> WallMeshes;
	
	// ---------- FUNCTIONS ---------- \\
	
	// ----- Built-in ----- \\
	
public:	
	ARailSection();
	
protected:
	virtual void BeginPlay() override;
	
	// ----- Editor ----- \\

#if WITH_EDITOR
public:
	virtual void PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
	
	// ----- Others ----- \\
	
public:
	virtual void FetchDevSettings();
	virtual void GiveSectionData(FSection NewSection);
	virtual void UpdateSectionData();
	virtual FVector GetLocalPositionForIndex(int32 ModuleIndex, int32 RailIndex);
	
	// ----- Splines ----- \\

public:
	/**
	 * Connect this module & the given module
	 * The given section will come after this section
	 */
	UFUNCTION(BlueprintCallable, Category="Rails")
	void ConnectModules(ARailSection* RailSection);
	
protected:
	virtual void PrepareArrays();
	
	virtual void SetSplinePointValues(const FVector StartPos, const FVector EndPos, USplineComponent* Spline);
	virtual void CreateSplinePerConnection(FRailModulePoint& Point, TArray<ERailNodeConnection> Directions, int32 ModuleIndex, int32 RailIndex);
	virtual void CreateSplinePerUnlinkedConnection(FRailModulePoint& Point, TArray<ERailNodeConnection> Directions, int32 ModuleIndex, int32 RailIndex);
	virtual void CreateWalls(FRailModulePoint& Point, TArray<ERailNodeConnection> Walls, int32 ModuleIndex, int32 RailIndex);
	
	virtual void CreateSplines();
	virtual USplineComponent* CreateSplineComponent(FName ComponentName);
	virtual UStaticMeshComponent* CreateWallMeshComponent(FName ComponentName);
	
	virtual void SetPointsPositions();
	virtual void BuildMeshForSpline(USplineComponent* Spline);
	virtual void BuildSplineMeshes();
	virtual void BuildStartRails();
	virtual void BuildStartRailsOfModule(int32 ModuleIndex);
	virtual void RegisterSplineMesh(USplineMeshComponent* SplineMesh, USplineComponent* Spline);
	
	virtual void CreateObjects();
	
	// ----- Cleaning ----- \\
	
	virtual void ClearOldSplines();
	virtual void ClearOldSplineMesh();
	virtual void ClearOldStartRails();
	virtual void ClearWalls();
	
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
	UFUNCTION(BlueprintCallable, Category="Rails")
	void GivePreviousRailSection(ARailSection* RailSection);
	
	/**
	 * Get an array of pointers to the module's points. 
	 * @param ModuleIndex The index of the module in the list
	 */
	TArray<FRailModulePoint*> GetModulePoints(int ModuleIndex = 0);
	
	UFUNCTION(BlueprintCallable, Category="Rails")
	virtual void SetupSection();
	
	UFUNCTION(BlueprintCallable, Category="Rails")
	virtual USplineComponent* GetSplineFromSplineMesh(USplineMeshComponent* SplineMesh, int32 NumRecursions = 0);
	
	UFUNCTION(BlueprintCallable, Category="Rails")
	virtual void GetPointIndexFromLocalPos(FVector Position, int32& ModuleIndex, int32& RailIndex);
	virtual FRailModulePoint* GetRailModulePointFromWorldPosition(FVector WorldPosition); 
};