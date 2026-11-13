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
		FirstPointPtr->Points.Add(ERailNodeConnection::Splitting, FirstPointPtr);
		FirstPointPtr->Splines.Add(ERailNodeConnection::Splitting, Spline);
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
			
			LastModulePoints[RailIndex]->Points[PointPair.Key] = LastModulePoints[ConnectedRailIndex];
		}
	}
	
	//TArray<FRailModulePoint*> FirstModulePoints = RailSection->GetModulePoints();
	//FRailModule& ModuleToConnect = Direction == ERailJunctionDirection::Left ? LeftModule : RightModule;
	
	//int32 NumPoints = ModuleToConnect.Points.Num();
	
	/*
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
	*/
	
	RailSection->GiveNextRailSection(this);
}