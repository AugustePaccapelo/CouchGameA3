// Fill out your copyright notice in the Description page of Project Settings.


#include "Rails/RailMerge.h"
#include "Components/SplineComponent.h"

// ----- Built-It ----- \\

ARailMerge::ARailMerge()
{
	for (int i = 0; i < 4; ++i)
	{
		FName CompName = FName(*FString::Printf(TEXT("SplineJunction_%d"), i));
		USplineComponent* NewSpline = CreateDefaultSubobject<USplineComponent>(CompName);
		NewSpline->SetupAttachment(SplinesContainer);
		JunctionsSplines.Add(NewSpline);
	}
}

// ----- Editor ----- \\

#if WITH_EDITOR
void ARailMerge::PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	
	if (!HasAnyFlags(RF_ClassDefaultObject) && PropertyChangedEvent.GetPropertyName() == GET_MEMBER_NAME_CHECKED(ARailMerge, bBuildSection) && bBuildSection)
	{
		Modify();
		
		bBuildSection = false;
		
		FetchDevSettings();
		
		if (!FetchSectionData())
		{
			return;
		}
		
		SetupSection();
	}
}
#endif

// ----- ARailSection ----- \\

void ARailMerge::CreateSplines()
{
	Super::CreateSplines();
	
	// Assign & place splines for junctions
	int NumRight = RightPoints.Num();
	int NumLeft = LeftPoints.Num();
	
	for (int i = 0; i < NumRight + NumLeft; ++i)
	{
		// Do first the left rails, when finished do the right rails
		int PointIndex = i < NumLeft ? i : i - NumLeft;
		
		int SplineIndex = i < NumLeft ? i : NumRails + i;
		
		if (!JunctionsSplines.IsValidIndex(SplineIndex))
		{
			continue;
		}
		
		USplineComponent* Spline = JunctionsSplines[SplineIndex];
		
		if (!IsValid(Spline))
		{
			UE_LOG(LogTemp, Warning, TEXT("Spline at index %d is null"), PointIndex);
			continue;
		}
		
		FRailModulePoint* FirstPointPtr = i < NumLeft ?
			&LeftModule.Points[PointIndex] : 
			&RightModule.Points[PointIndex];
		FirstPointPtr->SectionOwner = this;
		
		FVector FirstPointPos = GetLocalPositionForIndex(0, PointIndex);
		FirstPointPos.Y += MaxSectionWidth * (i < NumLeft ? -1.0f : 1.0f);
		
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
		LastPointPtr->SectionOwner = this;
		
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

// ----- ARailSection ----- \\

void ARailMerge::PrepareArrays()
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

void ARailMerge::BuildSplineMeshes()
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

void ARailMerge::CreateSplinePerConnection(FRailModulePoint& Point, TArray<ERailNodeConnection> Directions, int32 ModuleIndex, int32 RailIndex)
{
	for (ERailNodeConnection Connection : Directions)
	{
		int32 NewRailIndex = RailIndex + RailsIndexChanges[Connection].RailIndexChange;
		
		if (NewRailIndex < 0)
		{
			continue;
		}
		if (ModuleIndex+1 < NumModules && NewRailIndex >= Modules[ModuleIndex+1].Points.Num())
		{
			continue;
		}
		if (ModuleIndex+1 >= NumModules && NewRailIndex >= NumRails + NumLeftSplit + NumRightSplit)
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

void ARailMerge::CreateJunctionsSplines()
{
	const int NumTotalSplit = RailsIndexSplitting.Num();
	int LastModuleIndex = Modules.Num() - 1;
	
	for (TPair<int, ERailJunctionDirection> SplitPair : RailsIndexSplitting)
	{
		if (SplitPair.Value == ERailJunctionDirection::Right)
		{
			NumRightSplit++;
		}
		else
		{
			NumLeftSplit++;
		}
	}
	
	int BaseNum = Modules[LastModuleIndex].Points.Num();
	Modules[LastModuleIndex].Points.SetNum(NumLeftSplit + NumRightSplit + BaseNum);

	for (int i = 0; i < Modules[LastModuleIndex].Points.Num(); ++i)
	{
		Modules[LastModuleIndex].Points[i].SectionOwner = this;
		Modules[LastModuleIndex].Points[i].RailIndex = i;
		
		if (RailsIndexSplitting.Contains(i))
		{
			FRailModulePoint* Point = &Modules[LastModuleIndex].Points[i];
			
			if (RailsIndexSplitting[i] == ERailJunctionDirection::Right)
			{
				Point->Direction = ERailJunctionDirection::Right;
				RightPoints.Add(Point);
			}
			else
			{
				Point->Direction = ERailJunctionDirection::Left;
				LeftPoints.Add(Point);
			}
		}
	}
	
	LeftModule.Points.SetNum(NumLeftSplit);
	RightModule.Points.SetNum(NumRightSplit);
}

void ARailMerge::FixModule()
{
	// Ce truc ca realigne les points centraux
	
	int LastModuleIndex = Modules.Num() - 1;
	
	for (int i = 0; i < Modules[LastModuleIndex].Points.Num(); ++i)
	{
		int RailIndex = i + NumLeftSplit;
    
		Modules[LastModuleIndex].Points[i].Connections |= static_cast<int32>(ERailNodeConnection::Front);
       
		if (RailIndex + NumRightSplit >= Modules[LastModuleIndex].Points.Num())
		{
			continue;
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

bool ARailMerge::FetchSectionData()
{
	USectionDataAsset* LoadedData = SectionDataAsset.LoadSynchronous();
		
	if (!LoadedData || !LoadedData->Sections.Contains(SectionName))
	{
		UE_LOG(LogTemp, Error, TEXT("Loaded data not valid or does not contain section name."))
		return false;
	}

	GiveSectionData(LoadedData->Sections[SectionName]);

	return true;
}

TArray<int32> ARailMerge::GetRailsSeperation()
{
	return {NumLeftSplit, Modules[Modules.Num() - 1].Points.Num(), NumRightSplit};
}

void ARailMerge::ConnectSubModule(ARailSection* RailSection, ERailJunctionDirection Direction)
{
	TArray<FRailModulePoint*> LastModulePoints = RailSection->GetModulePoints(NumModules-1);
	
	FRailModule& ModuleToConnect = Direction == ERailJunctionDirection::Left ? LeftModule : RightModule;
	int32 NumPoints = FMath::Min(LastModulePoints.Num(), ModuleToConnect.Points.Num());
	
	for (int RailIndex = 0; RailIndex < NumPoints; ++RailIndex)
	{
		for (TPair<ERailNodeConnection, FRailModulePoint*> PointPair : LastModulePoints[RailIndex]->Points)
		{
			int32 ConnectedRailIndex = RailIndex + RailsIndexChanges[PointPair.Key].RailIndexChange;
			
			if (ConnectedRailIndex < 0 || ConnectedRailIndex >= LastModulePoints.Num())
			{
				continue;
			}
			
			ModuleToConnect.Points[RailIndex].RailIndex = RailIndex;
			LastModulePoints[RailIndex]->Points[PointPair.Key] = &ModuleToConnect.Points[RailIndex];
			LastModulePoints[RailIndex]->NextPoint = &ModuleToConnect.Points[RailIndex];
		}
	}
	
	RailSection->GiveNextRailSection(this);
}