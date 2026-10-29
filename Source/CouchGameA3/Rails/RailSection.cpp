// Fill out your copyright notice in the Description page of Project Settings.


#include "RailSection.h"
#include "SplineTreeComponent.h"

// ---------- STRUCTS ----------- \\

// ----- FRailNodeInfos ----- \\

bool FRailNodeInfos::DoesConnectionsInclude(const ERailNodeConnection Connection)
{
	return (Connections & static_cast<int32>(Connection)) != 0;
}

// ---------- CLASS ---------- \\

// ----- ARailSection ----- \\

ARailSection::ARailSection()
{
	PrimaryActorTick.bCanEverTick = false;
	
	RootComponent = CreateDefaultSubobject<USceneComponent>("RootComponent");
	
	RailSplineTreeContainer = CreateDefaultSubobject<USceneComponent>("RailSplineTreeContainer");
	RailSplineTreeContainer->SetupAttachment(RootComponent);
}

void ARailSection::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	
	CreateBaseSplines();
	BuildSplinesJunctions();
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

void ARailSection::CreateBaseSplines_Implementation()
{
	// Set arrays sizes
	
	Modules.SetNum(NumModules);
	
	for (FRailModuleInfos& Module : Modules)
	{
		Module.Nodes.SetNum(NumRails);
	}

	// Clear potential already built splines
	
	if (RailSplineTreeContainer)
	{
		TArray<USceneComponent*> ContainerChilds;
		RailSplineTreeContainer->GetChildrenComponents(true, ContainerChilds);
		for (USceneComponent* Child : ContainerChilds)
		{
			if (Child)
			{
				Child->DestroyComponent();
			}
		}
	}
	
	for (USplineTreeComponent* SplineTree : MainSplines)
	{
		if (SplineTree)
		{
			SplineTree->DestroyComponent();
		}
	}
	
	MainSplines.Empty();
	
	// Create base splines
	
	if (NumRails == 0 || NumModules == 0)
	{
		UE_LOG(LogTemp, Error, TEXT("RailSection : CreateBaseSplines : NumRails or NumModules is 0."));
		return;
	}
	
	float RailsSpacing = WidthAllowed / (NumRails - 1);
	float RailsStart = -WidthAllowed / 2.0f;
	float ModuleLength = LengthAllowed / NumModules;
	float ModuleStart = -LengthAllowed / 2.0f;
	
	for (int i = 0; i < NumRails; ++i)
	{
		FName CompName = FName(*FString::Printf(TEXT("SplineTree_%d"), i));
		USplineTreeComponent* SplineTree = CreateSplineTreeComponent(CompName);
		
		if (!SplineTree)
		{
			UE_LOG(LogTemp, Error, TEXT("RailSection : CreateBaseSplines : SplineTree created is null, continue."));
			continue;
		}
		
		MainSplines.Add(SplineTree);
		
		FVector SplinePos = {0, RailsStart + RailsSpacing * i, 0};
		
		SplineTree->SetRelativeLocation(SplinePos);
		
		// Modules + 1 so we add the end point of the section
		for (int j = 0; j < NumModules + 1; ++j)
		{
			FVector PointPos = {ModuleStart + ModuleLength * j, 0, 0};
			
			SplineTree->AddSplinePoint(PointPos, ESplineCoordinateSpace::Local);
		}
	}
}

void ARailSection::BuildSplinesJunctions_Implementation()
{
	ClearSplinesJunctions();
	
	int32 NumRailInModule = 0;
	USplineTreeComponent* SplineTree = nullptr;
	FName CompName = "";
	
	// Go through all modules
	for (int ModuleIndex = 0; ModuleIndex < Modules.Num(); ++ModuleIndex)
	{
		// Go through all rails (max 4)
		NumRailInModule = Modules[ModuleIndex].Nodes.Num();
		for (int RailIndex = 0; RailIndex < NumRailInModule; ++RailIndex)
		{
			FRailNodeInfos& NodeInfos = Modules[ModuleIndex].Nodes[RailIndex];
			// Handle left junction
			if (RailIndex != 0 && NodeInfos.DoesConnectionsInclude(ERailNodeConnection::Left))
			{
				CompName = FName(*FString::Printf(TEXT("SplineTreeLeft_%d_%d"), ModuleIndex, RailIndex));
				SplineTree = CreateSplineTreeComponent(CompName);
				
				if (!SplineTree)
				{
					UE_LOG(LogTemp, Error, TEXT("RailSection : BuildSplinesJunctions : SplineTree created is null, continue."));
					continue;
				}
				
				SplinesJunctions.Add(SplineTree);
				
				SplineTree->AddSplinePoint(FVector::ZeroVector, ESplineCoordinateSpace::World);
				SplineTree->AddSplinePoint(FVector::ZeroVector, ESplineCoordinateSpace::World);
				// RailIndex is right rail, RailIndex - 1 is left rail
				// ModuleIndex is the first module, ModuleIndex is the next module
				MainSplines[RailIndex]->AddJonction(SplineTree, 0, ModuleIndex, 2);
				MainSplines[RailIndex - 1]->AddJonction(SplineTree, 1, ModuleIndex + 1, 2);
			}
			// Handle right junction
			if (RailIndex != NumRailInModule - 1 && NodeInfos.DoesConnectionsInclude(ERailNodeConnection::Right))
			{
				CompName = FName(*FString::Printf(TEXT("SplineTreeRight_%d_%d"), ModuleIndex, RailIndex));
				SplineTree = CreateSplineTreeComponent(CompName);
				
				if (!SplineTree)
				{
					UE_LOG(LogTemp, Error, TEXT("RailSection : BuildSplinesJunctions : SplineTree created is null, continue."));
					continue;
				}
				
				SplinesJunctions.Add(SplineTree);
				
				SplineTree->AddSplinePoint(FVector::ZeroVector, ESplineCoordinateSpace::World);
				SplineTree->AddSplinePoint(FVector::ZeroVector, ESplineCoordinateSpace::World);
				// RailIndex is left rail, RailIndex + 1 is right rail
				// ModuleIndex is the first module, ModuleIndex is the next module
				MainSplines[RailIndex]->AddJonction(SplineTree, 0, ModuleIndex, 2);
				MainSplines[RailIndex + 1]->AddJonction(SplineTree, 1, ModuleIndex + 1, 2);
			}
		}
	}
}

void ARailSection::BuildSplineMeshes_Implementation()
{
	
}

void ARailSection::ClearSplinesJunctions_Implementation()
{
	for (USplineTreeComponent* SplineTree : SplinesJunctions)
	{
		if (SplineTree)
		{
			SplineTree->DestroyComponent();
		}
	}
	
	SplinesJunctions.Empty();
}

USplineTreeComponent* ARailSection::CreateSplineTreeComponent_Implementation(FName ComponentName)
{
	if (!IsValid(RailSplineTreeContainer))
	{
		UE_LOG(LogTemp, Error, TEXT("RailSection : CreateSplineTreeComponent : Container is null."));
		return nullptr;
	}
	
	USplineTreeComponent* SplineTree =
		NewObject<USplineTreeComponent>(
			this,
			USplineTreeComponent::StaticClass(),
			ComponentName,
			RF_Transactional
		);
	
	if (!IsValid(SplineTree))
	{
		UE_LOG(LogTemp, Error, TEXT("RailSection : CreateSplineTreeComponent : SplineTree created is null."));
		return nullptr;
	}

	SplineTree->SetupAttachment(RailSplineTreeContainer);
	AddInstanceComponent(SplineTree);
	
	if (!SplineTree->IsRegistered())
	{
		SplineTree->RegisterComponent();
	}
	
	SplineTree->ClearSplinePoints();
	
	return SplineTree;
}