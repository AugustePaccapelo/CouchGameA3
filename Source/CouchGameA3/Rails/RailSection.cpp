// Fill out your copyright notice in the Description page of Project Settings.


#include "RailSection.h"

#include "SAnimNotifyShared.h"
#include "SplineTreeComponent.h"
#include "Components/SplineMeshComponent.h"
#include "CouchGameA3/Data/RailSectionsDataAsset.h"

// ---------- STRUCTS ----------- \\

// ----- FRailNodeInfos ----- \\

bool FRailModulePoint::DoesConnectionsInclude(const ERailNodeConnection Connection)
{
	return (Connections & static_cast<int32>(Connection)) != 0;
}

// ----- FRailModulePoint ----- \\



// ---------- CLASS ---------- \\

// ----- ARailSection ----- \\

// If need to update the spline in editor: 
// Constructor is called when compiling the blueprint, so we can build everything here
// Just need to compile to see the changes
// Don't forget to use CreateDefaultSubobject only during Constructing phase

ARailSection::ARailSection()
{
	PrimaryActorTick.bCanEverTick = false;
	
	RootComponent = CreateDefaultSubobject<USceneComponent>("RootComponent");
	
	RailSplineContainer = CreateDefaultSubobject<USceneComponent>("RailSplineTreeContainer");
	RailSplineContainer->SetupAttachment(RootComponent);
	
	NormalizeModules();
}

void ARailSection::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	
	CreateSplines();
	BuildSplineMeshes();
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
	int32 LastModuleIndex = RailSection->Modules.Num() - 1;
	if (LastModuleIndex < 0)
	{
		return;
	}
	FRailModule& LastModule = RailSection->Modules[LastModuleIndex];
	
	int32 NumPoints = LastModule.Points.Num();
	
	for (int RailIndex = 0; RailIndex < NumPoints; ++RailIndex)
	{
		FRailModulePoint& Point = LastModule.Points[RailIndex];
		
		for (TPair<ERailNodeConnection, FRailModulePoint*> PointPair : Point.Points)
		{
			int32 ConnectedRailIndex = RailIndex + RailsIndexChanges[PointPair.Key].RailIndexChange;
			if (ConnectedRailIndex < 0 || ConnectedRailIndex >= NumRails)
			{
				continue;
			}
			
			Point.Points[PointPair.Key] = &Modules[0].Points[ConnectedRailIndex];
		}
	}
}

void ARailSection::NormalizeModules_Implementation()
{
	Modules.SetNum(NumModules);
	
	for (FRailModule& Module : Modules)
	{
		Module.Points.SetNum(NumRails);
	}
}

void ARailSection::CreateSplines_Implementation()
{
	// It's brutal but only work in editor : 
	// We destroy & recreate all splines
	
	// Fetch section data
	
	if (!DataAsset)
	{
		UE_LOG(LogTemp, Error, TEXT("RailSection : CreateSplines : Data not found."));
		return;
	}
	
	if (!DataAsset->Sections.Contains(NameOfSectionToUse))
	{
		UE_LOG(LogTemp, Error, TEXT("RailSection : CreateSplines : Section name not found."));
		return;
	}
	
	Modules = DataAsset->Sections[NameOfSectionToUse].Modules;
	
	NumModules = DataAsset->Sections[NameOfSectionToUse].NumModules;
	NumRails = DataAsset->Sections[NameOfSectionToUse].NumRails;
	
	if (NumRails <= 0 || NumModules <= 0)
	{
		UE_LOG(LogTemp, Error, TEXT("RailSection : CreateSplines : NumRails or NumModules is 0."));
		return;
	}
	
	// Set arrays sizes
	
	TArray<USceneComponent*> ChildComps;
	RailSplineContainer->GetChildrenComponents(true, ChildComps);
	
	for (USceneComponent* ChildComp : ChildComps)
	{
		if (ChildComp)
		{
			ChildComp->DestroyComponent();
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
		}
	}
	
	AllSplines.Empty();
	
	// Compute sizes & start positions
	float WidthAllowedCm = WidthAllowed * 100;
	float LengthAllowedCm = LengthAllowed * 100;
	
	float RailsSpacing = NumRails == 1 ? 0.0f : WidthAllowedCm / (NumRails - 1);
	float RailsStart = -WidthAllowedCm / 2.0f;
	float ModuleLength = LengthAllowedCm / NumModules;
	float ModuleStart = -LengthAllowedCm / 2.0f;
	
	// Create splines
	
	TArray<ERailNodeConnection> Directions;
	FName CompName = "";
	USplineComponent* Spline = nullptr;
	
	for (int ModuleIndex = 0; ModuleIndex < NumModules; ++ModuleIndex)
	{
		for (int RailIndex = 0; RailIndex < NumRails; ++RailIndex)
		{
			Directions.Empty();
			FRailModulePoint& ExposedPoint = Modules[ModuleIndex].Points[RailIndex];
			
			// Set adjacent points
			
			if (RailIndex > 0)
			{
				ExposedPoint.LeftPoint = &Modules[ModuleIndex].Points[RailIndex - 1];				
			}
			if (RailIndex < NumRails - 1)
			{
				ExposedPoint.RightPoint = &Modules[ModuleIndex].Points[RailIndex + 1];
			}
			
			// Get rails directions
			
			if (ExposedPoint.DoesConnectionsInclude(ERailNodeConnection::Front))
			{
				Directions.Add(ERailNodeConnection::Front);
			}
			if (ExposedPoint.DoesConnectionsInclude(ERailNodeConnection::Right))
			{
				Directions.Add(ERailNodeConnection::Right);
			}
			if (ExposedPoint.DoesConnectionsInclude(ERailNodeConnection::Left))
			{
				Directions.Add(ERailNodeConnection::Left);
			}
			
			int32 NewModule = ModuleIndex + 1;
			int32 NewRailIndex = -1;
			
			for (ERailNodeConnection Connection : Directions)
			{
				NewRailIndex = RailIndex + RailsIndexChanges[Connection].RailIndexChange;
				
				if (NewRailIndex < 0 || NewRailIndex >= NumRails)
				{
					continue;
				}
				
				CompName = FName(*FString::Printf(TEXT("Module_%d_Rail_%d_Direction_%d"), 
					ModuleIndex, RailIndex, RailsIndexChanges[Connection].RailIndexChange));
				Spline = CreateSplineComponent(CompName);
				
				FVector StartPos = {
					ModuleStart + ModuleIndex * ModuleLength,
					RailsStart + RailsSpacing * RailIndex,
					0.0f
				};
				FVector EndPos = {
					ModuleStart + (ModuleIndex+1) * ModuleLength,
					RailsStart + RailsSpacing * NewRailIndex,
					0.0f
				};
				
				const FVector StartArrivingTangent = {ModuleLength, 0.0f, 0.0f};
				
				const FVector Direction = EndPos - StartPos;
				const float Length = Direction.Length();
				const FVector StartLeavingTangent = StartArrivingTangent;
				
				Spline->AddSplinePoint(StartPos, ESplineCoordinateSpace::Local);
				Spline->SetTangentsAtSplinePoint(
					0, StartArrivingTangent, StartLeavingTangent, 
					ESplineCoordinateSpace::Local
					);
				
				const FVector EndArrivingTangent = StartArrivingTangent;
				const FVector EndLeavingTangent = StartArrivingTangent;
				
				Spline->AddSplinePoint(EndPos, ESplineCoordinateSpace::Local);
				Spline->SetTangentsAtSplinePoint(
					1, EndArrivingTangent, EndLeavingTangent, 
					ESplineCoordinateSpace::Local
					);
				
				FRailModulePoint* NextPoint = nullptr;
				if (ModuleIndex < NumModules - 1)
				{
					NextPoint = &Modules[ModuleIndex+1].Points[NewRailIndex];
				}
				
				ExposedPoint.Splines.Add(Connection, Spline);
				ExposedPoint.Points.Add(Connection, NextPoint);
				
				AllSplines.Add(Spline);
			}
		}
	}
}

void ARailSection::BuildSplineMeshes_Implementation()
{
	if (!RailMesh)
    {
        return;
    }

    // Start by cleaning all old mesh
    for (USplineMeshComponent* SplineMesh : SplinesMeshs)
    {
        if (IsValid(SplineMesh))
        {
            SplineMesh->DestroyComponent();
        }
    }

    SplinesMeshs.Empty();

    // Create a mesh per segment
    for (USplineComponent* SplineComp : AllSplines)
    {
        if (!IsValid(SplineComp))
        {
            continue;
        }

        const int32 NumPoints = SplineComp->GetNumberOfSplinePoints();

        for (int32 PointIndex = 0; PointIndex < NumPoints - 1; ++PointIndex)
        {
            FVector StartPosition;
            FVector StartTangent;
            FVector EndPosition;
            FVector EndTangent;

            SplineComp->GetLocationAndTangentAtSplinePoint(
                PointIndex,
                StartPosition,
                StartTangent,
                ESplineCoordinateSpace::Local
            );

            SplineComp->GetLocationAndTangentAtSplinePoint(
                PointIndex + 1,
                EndPosition,
                EndTangent,
                ESplineCoordinateSpace::Local
            );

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
}

USplineComponent* ARailSection::CreateSplineComponent_Implementation(FName ComponentName)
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