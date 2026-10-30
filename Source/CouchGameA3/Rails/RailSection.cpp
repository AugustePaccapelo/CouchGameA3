// Fill out your copyright notice in the Description page of Project Settings.


#include "RailSection.h"

#include "SAnimNotifyShared.h"
#include "SplineTreeComponent.h"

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
	
	if (NumRails <= 0 || NumModules <= 0)
	{
		UE_LOG(LogTemp, Error, TEXT("RailSection : CreateSplines : NumRails or NumModules is 0."));
		return;
	}
	
	// Set arrays sizes
	
	Modules.SetNum(NumModules);
	
	for (FRailModule& Module : Modules)
	{
		Module.Points.SetNum(NumRails);
		
		// Clear splines already built
		
		for (FRailModulePoint& Point : Module.Points)
		{
			for (TPair<ERailNodeConnection, USplineComponent*> SplinePair : Point.Splines)
			{
				if (IsValid(SplinePair.Value))
				{
					SplinePair.Value->DestroyComponent();
				}
			}
			
			Point.Splines.Empty();
			Point.Points.Empty();
		}
	}
	
	// Compute sizes & start positions
	float RailsSpacing = NumRails == 1 ? 0.0f : WidthAllowed / (NumRails - 1);
	float RailsStart = -WidthAllowed / 2.0f;
	float ModuleLength = LengthAllowed / NumModules;
	float ModuleStart = -LengthAllowed / 2.0f;
	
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
			
			FRailModulePoint* NextPoint = nullptr;
			
			if (ModuleIndex < NumModules - 1)
			{
				NextPoint = &Modules[ModuleIndex+1].Points[RailIndex];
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
				
				ExposedPoint.Splines.Add(Connection, Spline);
				ExposedPoint.Points.Add(Connection, NextPoint);
			}
		}
	}
}

void ARailSection::BuildSplineMeshes_Implementation()
{
	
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