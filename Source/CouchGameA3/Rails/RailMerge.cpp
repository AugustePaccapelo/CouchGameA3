// Fill out your copyright notice in the Description page of Project Settings.


#include "Rails/RailMerge.h"
#include "Components/SplineComponent.h"

// ----- ARailSection ----- \\

void ARailMerge::CreateSplines()
{
	// Start of ARailSection CreateSplines()
	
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
			if (ModuleIndex < NumModules - 2)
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
	
	// End of ARailSection CreateSplines()
	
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
		
		FRailModulePoint* FirstPointPtr = i < NumLeft ?
			&LeftModule.Points[PointIndex] : 
			&RightModule.Points[PointIndex];
		
		float RailsSpacing = RailsSpacingDistance * 100;
		
		int NumRailInGroup = i < NumLeft ? NumLeft : NumRight;
		float SectionCenter = SectionWidth * 100 * (i < NumLeft ? -1.0f : 1.0f);
		
		float RailsStart = SectionCenter + ((NumRailInGroup - 1) / 2.0f) * -RailsSpacing;
		float ModulePos = -LengthAllowed * 100 / 2.0f;
		
		FVector FirstPointPos = {
			ModulePos,
			RailsStart + RailsSpacing * PointIndex,
			0
		};
		
		FirstPointPtr->PointPosition = FirstPointPos;
		
		if (Spline->GetNumberOfSplinePoints() < 1)
		{
			Spline->AddSplinePoint(FirstPointPos, ESplineCoordinateSpace::Local);
		}
		else
		{
			Spline->SetLocationAtSplinePoint(0, FirstPointPos, ESplineCoordinateSpace::Local);
		}
		
		FRailModulePoint* LastPointPtr = i < NumLeft ? LeftPoints[PointIndex] : RightPoints[PointIndex];
		
		FVector LastPointPos = LastPointPtr->PointPosition;
		
		if (Spline->GetNumberOfSplinePoints() < 2)
		{
			Spline->AddSplinePoint(LastPointPos, ESplineCoordinateSpace::Local);
		}
		else
		{
			Spline->SetLocationAtSplinePoint(Spline->GetNumberOfSplinePoints() - 1, LastPointPos, ESplineCoordinateSpace::Local);
		}
		
		Spline->UpdateSpline();
		
		FirstPointPtr->Connections |= static_cast<int32>(ERailNodeConnection::Splitting);
		FirstPointPtr->Points.Add(ERailNodeConnection::Splitting, LastPointPtr);
		FirstPointPtr->Splines.Add(ERailNodeConnection::Splitting, Spline);
		FirstPointPtr->NextPoint = LastPointPtr;
	}
	
	FixModule();
}

// ----- ARailJunction ----- \\

void ARailMerge::CreateJunctionsSplines()
{
	const int NumTotalSplit = RailsIndexSplitting.Num();
	int LastModuleIndex = Modules.Num() - 1;
	
	for (int i = 0; i < Modules[LastModuleIndex].Points.Num(); ++i)
	{
		if (RailsIndexSplitting.Contains(i))
		{
			if (RailsIndexSplitting[i] == ERailJunctionDirection::Right)
			{
				NumRightSplit++;
				RightPoints.Add(&Modules[LastModuleIndex].Points[i]);
			}
			else
			{
				NumLeftSplit++;
				LeftPoints.Add(&Modules[LastModuleIndex].Points[i]);
			}
		}
	}
	
	for (int i = 0; i < LastModuleIndex; ++i)
	{
		FRailModule& Module = Modules[i];
		Module.Points.SetNum(NumRails - NumTotalSplit);
	}
	
	LeftModule.Points.SetNum(NumRails);
	RightModule.Points.SetNum(NumRails);
}

void ARailMerge::FixModule()
{
	int LastModuleIndex = Modules.Num() - 1;
	
	for (int i = 0; i < Modules[LastModuleIndex-1].Points.Num(); ++i)
	{
		int RailIndex = i + NumLeftSplit;
	
		Modules[LastModuleIndex-1].Points[i].Connections |= static_cast<int32>(ERailNodeConnection::Front);
		
		if (RailIndex + NumRightSplit >= Modules[LastModuleIndex].Points.Num())
		{
			break;
		}
		
		FName CompName = FName(*FString::Printf(TEXT("Module_%d_Rail_%d_Direction_%d"), 
			LastModuleIndex-1, i, 0));
		USplineComponent* Spline = CreateSplineComponent(CompName);

		FRailModulePoint& Point = Modules[LastModuleIndex-1].Points[i];
		FRailModulePoint* NextPoint = nullptr;
		NextPoint = &Modules[LastModuleIndex].Points[RailIndex];
		
		SetSplinePointValues(Point.PointPosition, 
			NextPoint->PointPosition,
			Spline
		);
		
		Point.Splines.Add(ERailNodeConnection::Front, Spline);
		Point.Points.Add(ERailNodeConnection::Front, NextPoint);
		Point.NextPoint = NextPoint;
		
		AllSplines.Add(Spline);
	}
}

void ARailMerge::ConnectSubModule(ARailSection* RailSection, ERailJunctionDirection Direction)
{
	TArray<FRailModulePoint*> LastModulePoints = RailSection->GetModulePoints(NumModules-1);
	
	FRailModule& ModuleToConnect = Direction == ERailJunctionDirection::Left ? LeftModule : RightModule;
	int32 NumPoints = LastModulePoints.Num();
	
	for (int RailIndex = 0; RailIndex < NumPoints; ++RailIndex)
	{
		for (TPair<ERailNodeConnection, FRailModulePoint*> PointPair : LastModulePoints[RailIndex]->Points)
		{
			int32 ConnectedRailIndex = RailIndex + RailsIndexChanges[PointPair.Key].RailIndexChange;
			
			if (ConnectedRailIndex < 0 || ConnectedRailIndex >= LastModulePoints.Num())
			{
				continue;
			}
			
			LastModulePoints[RailIndex]->Points[PointPair.Key] = &ModuleToConnect.Points[RailIndex];
			LastModulePoints[RailIndex]->NextPoint = &ModuleToConnect.Points[RailIndex];
		}
	}
	
	RailSection->GiveNextRailSection(this);
}