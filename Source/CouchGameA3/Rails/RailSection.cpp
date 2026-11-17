// Fill out your copyright notice in the Description page of Project Settings.


#include "RailSection.h"

#include "Chaos/ChaosPerfTest.h"
#include "Components/SplineComponent.h"
#include "Components/SplineMeshComponent.h"
#include "CouchGameA3/Data/RailSectionsDataAsset.h"
#include "GameFramework/SpawnerShootable.h"

// ---------- STRUCTS ----------- \\

// ----- FRailNodeInfos ----- \\

bool FRailModulePoint::DoesConnectionsInclude(const ERailNodeConnection Connection) const
{
	return (Connections & static_cast<int32>(Connection)) != 0;
}

TArray<ERailNodeConnection> FRailModulePoint::GetConnectionsAsArray(TArray<ERailNodeConnection> Filter, bool bFilterAsWhiteList) const
{
	TArray<ERailNodeConnection> Result;
	
	if (bFilterAsWhiteList)
	{
		// Only accept elements in the filter
		for (ERailNodeConnection FilterConnection : Filter)
		{
			if (DoesConnectionsInclude(FilterConnection))
			{
				Result.Add(FilterConnection);
			}
		}
	}
	else
	{
		// Only accept elements that aren't in the filter
		for (int i = 0; i < NumEnumValues; ++i)
		{
			ERailNodeConnection Connection = static_cast<ERailNodeConnection>(1 << i);
			if (!Filter.Contains(Connection))
			{
				Result.Add(Connection);
			}
		}
	}
	
	return Result;
}

// ---------- CLASS ---------- \\

// ----- ARailSection ----- \\

// ----- Built-In ----- \\

// If need to update the spline in editor: 
// Constructor is called when compiling the blueprint, so we can build everything here
// Just need to compile to see the changes
// Don't forget to use CreateDefaultSubobject only during Constructing phase
// /!\ The data asset can't load properly during the constructor phase, it's too early. 
// Need to create all splines and then in OnConstruction hide / destroy unused splines. /!\

ARailSection::ARailSection()
{
	PrimaryActorTick.bCanEverTick = false;
	
	RootSceneComp = CreateDefaultSubobject<USceneComponent>("RootComponent");
	SetRootComponent(RootSceneComp);
	
	RailSplineContainer = CreateDefaultSubobject<USceneComponent>("RailSplineTreeContainer");
	RailSplineContainer->SetupAttachment(RootComponent);
	
	NormalizeModules();
}

void ARailSection::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	
	//TODO: We should probably recreate the splines at the demand of the user with a button in the editor
	CreateSplines();
	BuildSplineMeshes();
}

void ARailSection::BeginPlay()
{
	Super::BeginPlay();
}

// ----- Editor ----- \\

#if WITH_EDITOR
void ARailSection::PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
}
#endif

// ----- Splines ----- \\

void ARailSection::ConnectModules(ARailSection* RailSection)
{
	int32 LastModuleIndex = Modules.Num() - 1;
	if (LastModuleIndex < 0)
	{
		return;
	}
	FRailModule& LastModule = Modules[LastModuleIndex];
	
	int32 NumPoints = LastModule.Points.Num();
	
	for (int RailIndex = 0; RailIndex < NumPoints; ++RailIndex)
	{
		FRailModulePoint& Point = LastModule.Points[RailIndex];
		
		for (TPair<ERailNodeConnection, FRailModulePoint*> PointPair : Point.Points)
		{
			int32 ConnectedRailIndex = RailIndex + RailsIndexChanges[PointPair.Key].RailIndexChange;
			if (ConnectedRailIndex < 0 || ConnectedRailIndex >= RailSection->Modules[0].Points.Num())
			{
				continue;
			}
			
			Point.Points[PointPair.Key] = &RailSection->Modules[0].Points[ConnectedRailIndex];
		}
		
		Point.NextPoint = &RailSection->Modules[0].Points[RailIndex];
	}
	
	GiveNextRailSection(RailSection);
}

void ARailSection::NormalizeModules()
{
	Modules.SetNum(NumModules);
	
	for (FRailModule& Module : Modules)
	{
		Module.Points.SetNum(NumRails);
	}
}

bool ARailSection::TryFetchData()
{

	if (!DataLoaded || !DataAsset || DataAsset->GetName() != DataLoaded.GetName())
	{
		DataLoaded = DataAsset.LoadSynchronous();
	}
	
	if (!DataLoaded)
	{
		UE_LOG(LogTemp, Error, TEXT("RailSection : TryFetchData : Data not found."));
		return false;
	}
	
	if (!DataLoaded->Sections.Contains(NameOfSectionToUse))
	{
		UE_LOG(LogTemp, Error, TEXT("RailSection : TryFetchData : Section name not found."));
		return false;
	}
	
	Modules = DataLoaded->Sections[NameOfSectionToUse].Modules;
	
	NumModules = DataLoaded->Sections[NameOfSectionToUse].NumModules;
	NumRails = DataLoaded->Sections[NameOfSectionToUse].NumRails;
	
	if (NumRails <= 0 || NumModules <= 0)
	{
		UE_LOG(LogTemp, Error, TEXT("RailSection : TryFetchData : NumRails or NumModules is 0."));
		return false;
	}
	
	return true;
}

void ARailSection::PrepareArrays()
{
	for (USplineComponent* Spline : AllSplines)
	{
		if (Spline)
		{
			Spline->DestroyComponent();
		}
	}
	
	Modules.SetNum(NumModules);
	
	for (FRailModule& Module : Modules)
	{
		Module.Points.SetNum(NumRails);
		
		for (FRailModulePoint& Point : Module.Points)
		{
			Point.Splines.Empty();
			Point.Points.Empty();
			Point.SectionOwner = this;
		}
	}
	
	AllSplines.Empty();
}

void ARailSection::SetSplinePointValues(FVector StartPos, FVector EndPos, USplineComponent* Spline)
{
	if (Spline->GetNumberOfSplinePoints() <= 0)
	{
		Spline->AddSplinePoint(StartPos, ESplineCoordinateSpace::Local);
	}
	else
	{
		Spline->SetLocationAtSplinePoint(0, StartPos, ESplineCoordinateSpace::Local);
	}
	Spline->SetTangentsAtSplinePoint(
		0, SplineTangent, SplineTangent, 
		ESplineCoordinateSpace::Local
		);

	if (Spline->GetNumberOfSplinePoints() <= 1)
	{
		Spline->AddSplinePoint(EndPos, ESplineCoordinateSpace::Local);
	}
	else
	{
		Spline->SetLocationAtSplinePoint(Spline->GetNumberOfSplinePoints()-1, EndPos, ESplineCoordinateSpace::Local);
	}
	Spline->SetTangentsAtSplinePoint(
		1, SplineTangent, SplineTangent, 
		ESplineCoordinateSpace::Local
		);
}

void ARailSection::SetPointsPositions()
{
	float RailsSpacing = RailsSpacingDistance * 100;
	float LengthAllowedCm = LengthAllowed * 100;
	float ModuleLength = LengthAllowedCm / Modules.Num();
	float ModuleStart = -LengthAllowedCm / 2.0f;
	
	for (int ModuleIndex = 0; ModuleIndex < Modules.Num(); ++ModuleIndex)
	{
		for (int RailIndex = 0; RailIndex < Modules[ModuleIndex].Points.Num(); ++RailIndex)
		{
			float RailsStart = ((Modules[ModuleIndex].Points.Num() - 1) / 2.0f) * -RailsSpacing;
			
			FRailModulePoint& Point = Modules[ModuleIndex].Points[RailIndex];
			Point.PointPosition = {
				ModuleStart + ModuleLength * ModuleIndex,
				  RailsStart + RailsSpacing * RailIndex,
				0
			};
		}
	}
	
	LastPointsPos.Empty();
	
	int NumRail = Modules[Modules.Num() - 1].Points.Num();
	float RailsStart = ((NumRail - 1) / 2.0f) * -RailsSpacing;
	for (int RailIndex = 0; RailIndex < NumRail; ++RailIndex)
	{
		LastPointsPos.Add({
			ModuleStart + ModuleLength * Modules.Num(),
			RailsStart + RailsSpacing * RailIndex,
			0
		});
	}
}

void ARailSection::CreateSplinePerConnection(FRailModulePoint& Point, TArray<ERailNodeConnection> Directions, int32 ModuleIndex, int32 RailIndex)
{
	for (ERailNodeConnection Connection : Directions)
	{
		int32 NewRailIndex = RailIndex + RailsIndexChanges[Connection].RailIndexChange;
				
		if (NewRailIndex < 0 || NewRailIndex >= NumRails)
		{
			continue;
		}
		if (ModuleIndex+1 < NumModules && NewRailIndex >= Modules[ModuleIndex+1].Points.Num())
		{
			continue;
		}		
		
		FName CompName = FName(*FString::Printf(TEXT("Module_%d_Rail_%d_Direction_%d"), 
			ModuleIndex, RailIndex, RailsIndexChanges[Connection].RailIndexChange));
		USplineComponent* Spline = CreateSplineComponent(CompName);
		
		FRailModulePoint* NextPoint = nullptr;
		if (ModuleIndex < NumModules - 1)
		{
			NextPoint = &Modules[ModuleIndex+1].Points[NewRailIndex];
		}

		FVector EndPos = NextPoint ? NextPoint->PointPosition : LastPointsPos[NewRailIndex];
		
		SetSplinePointValues(Point.PointPosition, EndPos, Spline);
		
		Point.Splines.Add(Connection, Spline);
		Point.Points.Add(Connection, NextPoint);

		AllSplines.Add(Spline);
	}
}

void ARailSection::CreateSplines()
{
	// It's brutal but only called in editor : 
	// We destroy & recreate all splines
	
	if (!TryFetchData())
	{
		UE_LOG(LogTemp, Error, TEXT("RailSection : CreateSplines : Failed to fetch data."));
		return;
	}
	
	PrepareArrays();
	
	SetPointsPositions();
	
	for (int ModuleIndex = 0; ModuleIndex < NumModules; ++ModuleIndex)
	{
		for (int RailIndex = 0; RailIndex < Modules[ModuleIndex].Points.Num(); ++RailIndex)
		{
			FRailModulePoint& ExposedPoint = Modules[ModuleIndex].Points[RailIndex];
			
			// Set adjacent points
			if (RailIndex > 0)
			{
				ExposedPoint.LeftPoint = &Modules[ModuleIndex].Points[RailIndex - 1];				
			}
			if (RailIndex < Modules[ModuleIndex].Points.Num() - 1)
			{
				ExposedPoint.RightPoint = &Modules[ModuleIndex].Points[RailIndex + 1];
			}
			if (Modules.IsValidIndex(ModuleIndex + 1) && Modules[ModuleIndex + 1].Points.IsValidIndex(RailIndex))
			{
				ExposedPoint.NextPoint = &Modules[ModuleIndex + 1].Points[RailIndex];
			}
			
			// Get rails directions
			
			TArray<ERailNodeConnection> Directions = ExposedPoint.GetConnectionsAsArray({
				ERailNodeConnection::Front,
				ERailNodeConnection::Left,
				ERailNodeConnection::Right
			}, true);
			
			CreateSplinePerConnection(ExposedPoint, Directions, ModuleIndex, RailIndex);
		}
	}
}

void ARailSection::ClearOldSplineMesh()
{
	for (USplineMeshComponent* SplineMesh : SplinesMeshs)
	{
		if (IsValid(SplineMesh))
		{
			SplineMesh->DestroyComponent();
		}
	}

	SplinesMeshs.Empty();
}

void ARailSection::BuildMeshForSpline(USplineComponent* Spline)
{
	if (!IsValid(Spline) || !IsValid(RailMesh))
	{
		return;
	}
	
	constexpr float MeshLength = 200;
	const float SplineLength = Spline->GetSplineLength();
	
	if (SplineLength <= KINDA_SMALL_NUMBER)
	{
		return;
	}
	
	const int NumberOfMesh = FMath::CeilToInt(SplineLength / MeshLength);
	
	const float SplineMeshLength = SplineLength / NumberOfMesh; 
	
	for (int MeshIndex = 0; MeshIndex < NumberOfMesh; ++MeshIndex)
	{
		float StartDistance = SplineMeshLength * MeshIndex;
		float EndDistance = FMath::Min(SplineMeshLength * (MeshIndex + 1), SplineLength);
		
		FVector StartPosition = Spline->GetLocationAtDistanceAlongSpline(StartDistance,
			ESplineCoordinateSpace::Local);
		FVector StartTangent = Spline->GetTangentAtDistanceAlongSpline(StartDistance,
			ESplineCoordinateSpace::Local);
		
		FVector EndPosition = Spline->GetLocationAtDistanceAlongSpline(EndDistance,
			ESplineCoordinateSpace::Local);
		FVector EndTangent = Spline->GetTangentAtDistanceAlongSpline(EndDistance,
			ESplineCoordinateSpace::Local);
		
		StartTangent = StartTangent.GetSafeNormal() * SplineMeshLength;
		EndTangent = EndTangent.GetSafeNormal() * SplineMeshLength;
		
		USplineMeshComponent* NewMesh =
			NewObject<USplineMeshComponent>(this);

		if (!NewMesh)
		{
			continue;
		}
		
		NewMesh->SetupAttachment(RailSplineContainer);
		NewMesh->SetMobility(EComponentMobility::Movable);
		NewMesh->SetStaticMesh(RailMesh);

		// If the asset don't use the good forward axis
		NewMesh->SetForwardAxis(ESplineMeshAxis::Z, false);

		NewMesh->SetStartAndEnd(
			StartPosition,
			StartTangent,
			EndPosition,
			EndTangent,
			false
		);

		AddInstanceComponent(NewMesh);
		NewMesh->RegisterComponent();
		NewMesh->UpdateMesh();

		SplinesMeshs.Add(NewMesh);
	}
}

void ARailSection::BuildSplineMeshes()
{
	if (!RailMesh)
    {
        return;
    }

    ClearOldSplineMesh();
    
    // Create a mesh per segment
    for (USplineComponent* SplineComp : AllSplines)
    {
        if (!IsValid(SplineComp))
        {
            continue;
        }

        BuildMeshForSpline(SplineComp);
    }
}

USplineComponent* ARailSection::CreateSplineComponent(FName ComponentName)
{
	if (HasAnyFlags(RF_ClassDefaultObject))
	{
		UE_LOG(LogTemp, Error,
			TEXT("CreateSplineComponent: called on the CDO."));
		return nullptr;
	}
	
	UWorld* World = GetWorld();
	if (!World)
	{
		UE_LOG(LogTemp, Error,
			TEXT("CreateSplineComponent: World is null."));
		return nullptr;
	}
	
	if (!IsValid(RailSplineContainer))
	{
		UE_LOG(LogTemp, Error, TEXT("RailSection : CreateSplineComponent : Container is null."));
		return nullptr;
	}
	
	USplineComponent* Spline =
		NewObject<USplineComponent>(
			this,
			USplineComponent::StaticClass(),
			ComponentName,
			RF_Transactional
		);
	
	//Spline->SetOverrideConstructionScript(true);
	
	//USplineComponent* Spline = CreateDefaultSubobject<USplineComponent>(ComponentName);
	
	if (!IsValid(Spline))
	{
		UE_LOG(LogTemp, Error, TEXT("RailSection : CreateSplineComponent : Spline created is null."));
		return nullptr;
	}
	
	Spline->SetupAttachment(RailSplineContainer);
	Spline->CreationMethod = EComponentCreationMethod::Instance;
	AddInstanceComponent(Spline);
	Spline->RegisterComponent();
	Spline->ClearSplinePoints();
	
	return Spline;
}

// ----- Others ----- \\

float ARailSection::GetSectionLength() const
{
	return LengthAllowed * 100.0f;
}

float ARailSection::GetSectionWidth() const
{
	return SectionWidth * 100.0f;
}

ARailSection* ARailSection::GetNextRailSection()
{
	return NextRailSection;
}

void ARailSection::GiveNextRailSection(ARailSection* RailSection)
{
	NextRailSection = RailSection;
}

TArray<FRailModulePoint*> ARailSection::GetModulePoints(int ModuleIndex)
{
	TArray<FRailModulePoint*> ResultPoints;
	if (ModuleIndex < 0 || ModuleIndex >= Modules.Num())
	{
		return ResultPoints;
	}
	
	int NumPoints = Modules[ModuleIndex].Points.Num();
	
	for (int i = 0; i < NumPoints; ++i)
	{
		FRailModulePoint* PointPtr = &Modules[ModuleIndex].Points[i];
		ResultPoints.Add(PointPtr);
	}
	
	return ResultPoints;
}

void ARailSection::SetupSection()
{
	TArray<USpawnerShootable*> Spawners;
	GetComponents<USpawnerShootable>(Spawners);
	
	for (USpawnerShootable* Spawner : Spawners)
	{
		Spawner->CreateShootable();
	}
}