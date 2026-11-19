// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "EditorUtilityActor.h"
#include "RailSection.h"
#include "Components/SplineMeshComponent.h"
//#include "IDetailRootObjectCustomization.h"
#include "RailSectionEditor.generated.h"


namespace ESplineMeshAxis
{
	enum Type : int;
}

struct FSectionObject;
class USectionDataAsset;
class USplineComponent;
class URailModulePointComponent;
class ULevelSectionsSettings;
/**
 * 
 */
UCLASS()
class COUCHGAMEA3_API ARailSectionEditor : public AEditorUtilityActor
{
	GENERATED_BODY()
	
	// ---------- VARIABLES ---------- \\
	
protected:
	UPROPERTY(BlueprintReadOnly, Transient)
	const ULevelSectionsSettings* LoadedSettings;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Transient)
	TArray<URailModulePointComponent*> Points;
	
	UPROPERTY(EditAnywhere, Transient)
	bool bRefreshSettings;
	UPROPERTY(EditAnywhere, Transient)
	bool bResetSection;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Transient)
	TObjectPtr<USectionDataAsset> DataAsset;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Transient)
	FName SectionName;
	UPROPERTY(EditAnywhere, Transient)
	bool bSaveSection;
	UPROPERTY(EditAnywhere, Transient)
	bool bLoadSection;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<USceneComponent> RootSceneComp;
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<USceneComponent> PointContainer;
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<USceneComponent> SplinesContainer;
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<USceneComponent> SplinesMeshContainer;
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<USceneComponent> ObjectsContainer;
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<USceneComponent> WallsContainer;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Transient)
	int32 NumRails = 4;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Transient)
	int32 NumModules = 5;

	int32 MaxNumRails = 4;
	int32 MaxNumModules = 10;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Transient)
	float RandomWeight = 1.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Transient)
	TArray<FSectionObject> GameplayObjects;
	
	UPROPERTY()
	TObjectPtr<UStaticMesh> RailMesh;
	float MeshLength;
	UPROPERTY()
	TEnumAsByte<ESplineMeshAxis::Type> RailMeshAxis;
	UPROPERTY()
	TObjectPtr<UStaticMesh> WallMesh;
	
	UPROPERTY(BlueprintReadOnly)
	float SectionLength;
	UPROPERTY(BlueprintReadOnly)
	float MaxSectionWidth;
	UPROPERTY(BlueprintReadOnly)
	float BaseRailSpacing;
	
	UPROPERTY()
	TArray<USplineComponent*> Splines;
	UPROPERTY()
	TArray<USplineMeshComponent*> SplineMeshes;
	UPROPERTY()
	TArray<UStaticMeshComponent*> WallMeshes;
	
	TMap<ERailNodeConnection, int32> RailsIndexChanges {
		{ERailNodeConnection::Left, -1},
		{ERailNodeConnection::Front, 0},
		{ERailNodeConnection::Right, 1}
	};
	TMap<ERailNodeConnection, FVector> ConnectionsRatios {
		{ERailNodeConnection::HalfForward, {0.5f, 1, 1}},
		{ERailNodeConnection::SmallForward, {0.25f, 1, 1}},
	};
	
	// ---------- FUNCTIONS ---------- \\
	
	// ----- Built-In ----- \\
	
public:
	ARailSectionEditor();
	virtual void OnConstruction(const FTransform& Transform) override;
#if WITH_EDITOR
public:
	virtual void PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
	
	// ----- Others ----- \\
	
public:
	UFUNCTION(BlueprintCallable)
	virtual FVector GetLocalPositionForIndex(int32 ModuleIndex, int32 RailIndex);
	virtual int GetPointIndex(int32 ModuleIndex, int32 RailIndex);
	virtual void BuildSection();
	
protected:
	// Constructor
	UFUNCTION(BlueprintCallable)
	virtual void RefreshSettings();
	virtual void VerifyVariables();
	virtual void CreateDefaultObjects();
	virtual void CreateDefaultPoints();
	
	// OnConstruction
	virtual void SetUsedPoints();
	virtual void ClearSplines();
	virtual void ClearSplinesMesh();
	virtual void ClearWalls();
	virtual void CreateSplines();
	virtual void CreateSplineBetweenPoint(int StartModuleIndex, int StartRailIndex, int EndModuleIndex, int EndRailIndex);
	virtual void CreateSplinePerUnlinkedConnection(URailModulePointComponent* Point, TArray<ERailNodeConnection> Directions, int32 ModuleIndex, int32 RailIndex);
	virtual void CreateWalls(URailModulePointComponent* Point, TArray<ERailNodeConnection> Walls, int32 ModuleIndex, int32 RailIndex);
	static void SetSplinePointValues(FVector StartPos, FVector EndPos, USplineComponent* Spline);
	virtual USplineComponent* CreateSplineComponent(FName ComponentName);
	virtual UStaticMeshComponent* CreateWallMeshComponent(FName ComponentName);
	virtual void BuildMeshForSpline(const USplineComponent* Spline);
	virtual void ShowGameplayObjects();
	
	// Utilities
	static void ShowNotification(const FText& Message, bool bSuccess);
	virtual void ResetConnections();
	virtual void SaveToData();
	virtual void LoadSectionData();
};