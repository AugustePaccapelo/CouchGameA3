// Fill out your copyright notice in the Description page of Project Settings.

#include "RailJunction.h"

#include <ThirdParty/ShaderConductor/ShaderConductor/External/DirectXShaderCompiler/include/dxc/DXIL/DxilConstants.h>

#include "ScreenPass.h"
#include "Components/SplineComponent.h"

// ----- Built-It ----- \\

ARailJunction::ARailJunction()
{
	for (int i = 0; i < 4; ++i)
	{
		FName CompName = FName(*FString::Printf(TEXT("SplineJunction_%d"), i));
		USplineComponent* NewSpline = CreateDefaultSubobject<USplineComponent>(CompName);
		NewSpline->SetupAttachment(RailSplineContainer);
		JunctionsSplines.Add(NewSpline);
	}
}

// ----- ARailSection ----- \\

void ARailJunction::SetPointsPositions()
{
	Super::SetPointsPositions();
}

void ARailJunction::PrepareArrays()
{
	Super::PrepareArrays();
	
	LeftPoints.Empty();
	RightPoints.Empty();
	NumLeftSplit = 0;
	NumRightSplit = 0;
	
	CreateJunctionsSplines();
	
	for (int i = JunctionsSplines.Num() - 1 - NumRightSplit; i >= NumLeftSplit; --i)
	{
		if (JunctionsSplines[i])
		{
			JunctionsSplines[i]->ClearSplinePoints();
		}
	}
}

void ARailJunction::CreateSplines()
{
	Super::CreateSplines();
	
	// Assign & place splines for junctions
	int NumRight = RightPoints.Num();
	int NumLeft = LeftPoints.Num();
	
	for (int i = 0; i < NumRight + NumLeft; ++i)
	{
		// Do first the left rails, when finished do the right rails
		int PointIndex = i < NumLeft ? i : i - NumLeft;
		
		int SplineIndex = i < NumLeft ? i : NumRails - NumRight + i - NumLeft;
		USplineComponent* Spline = JunctionsSplines[SplineIndex];
		
		if (!IsValid(Spline))
		{
			UE_LOG(LogTemp, Warning, TEXT("Spline at index %d is null"), PointIndex);
			continue;
		}
		
		FRailModulePoint* PointPtr = i < NumLeft ? LeftPoints[PointIndex] : RightPoints[PointIndex];
		
		FVector FirstPointPos = PointPtr->PointPosition;
		
		if (Spline->GetNumberOfSplinePoints() < 1)
		{
			Spline->AddSplinePoint(FirstPointPos, ESplineCoordinateSpace::Local);
		}
		else
		{
			Spline->SetLocationAtSplinePoint(0, FirstPointPos, ESplineCoordinateSpace::Local);
		}
		
		FRailModulePoint* LastPoint = i < NumLeft ?
			&LastLeftModule.Points[PointIndex] : 
			&LastRightModule.Points[PointIndex];
		
		float RailsSpacing = RailsSpacingDistance * 100;
		
		int NumRailInGroup = i < NumLeft ? NumLeft : NumRight;
		float SectionCenter = SectionWidth * 100 * (i < NumLeft ? -1.0f : 1.0f);
		
		float RailsStart = SectionCenter + ((NumRailInGroup - 1) / 2.0f) * -RailsSpacing;
		float ModulePos = LengthAllowed * 100 / 2.0f;
		
		FVector LastPointPos = {
			ModulePos,
			RailsStart + RailsSpacing * PointIndex,
			0
		};
		
		LastPoint->PointPosition = LastPointPos;
		
		if (Spline->GetNumberOfSplinePoints() < 2)
		{
			Spline->AddSplinePoint(LastPointPos, ESplineCoordinateSpace::Local);
		}
		else
		{
			Spline->SetLocationAtSplinePoint(Spline->GetNumberOfSplinePoints() - 1, LastPointPos, ESplineCoordinateSpace::Local);
		}
		
		Spline->UpdateSpline();
		
		PointPtr->Splines.Add(ERailNodeConnection::Splitting, Spline);
		PointPtr->Points.Add(ERailNodeConnection::Splitting, LastPoint);
	}
	
	FixFirstModuleRails();
}

void ARailJunction::CreateSplinePerConnection(FRailModulePoint& Point, TArray<ERailNodeConnection> Directions, int32 ModuleIndex, int32 RailIndex)
{
	Super::CreateSplinePerConnection(Point, Directions, ModuleIndex, RailIndex);
}

void ARailJunction::BuildSplineMeshes()
{
	Super::BuildSplineMeshes();
	
	for (USplineComponent* Spline : JunctionsSplines)
	{
		if (!Spline)
		{
			continue;
		}
		
		BuildMeshForSpline(Spline);
	}
}

// ----- Rails Junctions ----- \\

void ARailJunction::CreateJunctionsSplines()
{
	const int NumTotalSplit = RailsIndexSplitting.Num();
	
	for (int i = 0; i < Modules[0].Points.Num(); ++i)
	{
		// Remove connection to make it by hand later so it's well aligned
		Modules[0].Points[i].Connections &= ~static_cast<int32>(ERailNodeConnection::Front);
		Modules[0].Points[i].Connections &= ~static_cast<int32>(ERailNodeConnection::Right);
		Modules[0].Points[i].Connections &= ~static_cast<int32>(ERailNodeConnection::Left);
		
		if (RailsIndexSplitting.Contains(i))
		{
			Modules[0].Points[i].Connections |= static_cast<int32>(ERailNodeConnection::Splitting);
			
			if (RailsIndexSplitting[i] == ERailJunctionDirection::Right)
			{
				NumRightSplit++;
				RightPoints.Add(&Modules[0].Points[i]);
			}
			else
			{
				NumLeftSplit++;
				LeftPoints.Add(&Modules[0].Points[i]);
			}
		}
		else
		{
			Modules[0].Points[i].Connections &= ~static_cast<int32>(ERailNodeConnection::Splitting);
		}
	}
	
	for (int i = 1; i < NumModules; ++i)
	{
		FRailModule& Module = Modules[i];
		Module.Points.SetNum(NumRails - NumTotalSplit);
	}
	
	LastLeftModule.Points.SetNum(NumLeftSplit);
	LastRightModule.Points.SetNum(NumRightSplit);
}

void ARailJunction::FixFirstModuleRails()
{
	for (int i = 0; i < Modules[1].Points.Num(); ++i)
	{
		int RailIndex = i + NumLeftSplit;
	
		Modules[0].Points[RailIndex].Connections |= static_cast<int32>(ERailNodeConnection::Front);
		
		if (RailIndex + NumRightSplit >= Modules[0].Points.Num())
		{
			break;
		}
		
		FName CompName = FName(*FString::Printf(TEXT("Module_%d_Rail_%d_Direction_%d"), 
			0, RailIndex, 0));
		USplineComponent* Spline = CreateSplineComponent(CompName);

		FRailModulePoint& Point = Modules[0].Points[RailIndex];
		FRailModulePoint* NextPoint = nullptr;
		NextPoint = &Modules[1].Points[i];

		SetSplinePointValues(Point.PointPosition, 
			NextPoint->PointPosition,
			Spline
		);
		
		Point.Splines.Add(ERailNodeConnection::Front, Spline);
		Point.Points.Add(ERailNodeConnection::Front, NextPoint);

		AllSplines.Add(Spline);
	}
}

TArray<int32> ARailJunction::GetRailsSeperation()
{
	return {NumLeftSplit, Modules[Modules.Num() - 1].Points.Num(), NumRightSplit};
}

void ARailJunction::ConnectNextSubModule(ARailSection* RailSection, ERailJunctionDirection Direction)
{
	TArray<FRailModulePoint*> FirstModulePoints = RailSection->GetModulePoints();
	FRailModule& ModuleToConnect = Direction == ERailJunctionDirection::Left ? LastLeftModule : LastRightModule;
	
	int32 NumPoints = ModuleToConnect.Points.Num();
	
	for (int RailIndex = 0; RailIndex < NumPoints; ++RailIndex)
	{
		for (TPair<ERailNodeConnection, FRailModulePoint*> PointPair : ModuleToConnect.Points[RailIndex].Points)
		{
			int32 ConnectedRailIndex = RailIndex + RailsIndexChanges[PointPair.Key].RailIndexChange;
			
			if (ConnectedRailIndex < 0 || ConnectedRailIndex >= FirstModulePoints.Num())
			{
				continue;
			}
			
			ModuleToConnect.Points[RailIndex].Points[PointPair.Key] = FirstModulePoints[ConnectedRailIndex];
		}
	}
	
	GiveNextRailSection(RailSection);
}