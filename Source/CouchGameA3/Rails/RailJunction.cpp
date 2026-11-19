// Fill out your copyright notice in the Description page of Project Settings.

#include "RailJunction.h"
#include "Components/SplineComponent.h"

// ----- Built-It ----- \\

ARailJunction::ARailJunction()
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
void ARailJunction::PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (!HasAnyFlags(RF_ClassDefaultObject) && PropertyChangedEvent.GetPropertyName() == GET_MEMBER_NAME_CHECKED(ARailJunction, bBuildSection) && bBuildSection)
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
	for (FRailModulePoint* Point : LeftPoints)
	{
		if (Point)
		{
			Point->Connections &= ~static_cast<int32>(ERailNodeConnection::Front);
			Point->Direction = ERailJunctionDirection::Left;
		}
	}

	for (FRailModulePoint* Point : RightPoints)
	{
		if (Point)
		{
			Point->Connections &= ~static_cast<int32>(ERailNodeConnection::Front);
			Point->Direction = ERailJunctionDirection::Right;
		}
	}
	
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
		
		FRailModulePoint* PointPtr = i < NumLeft ? LeftPoints[PointIndex] : RightPoints[PointIndex];
		PointPtr->SectionOwner = this;
		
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
			&LeftModule.Points[PointIndex] : 
			&RightModule.Points[PointIndex];
		
		FVector LastPointPos = GetLocalPositionForIndex(NumModules, PointIndex);
		LastPointPos.Y += MaxSectionWidth * (i < NumLeft ? -1.0f : 1.0f);
		
		LastPoint->PointPosition = LastPointPos;
		LastPoint->SectionOwner = this;
		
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
		
		PointPtr->NextPoint = LastPoint;
	}
	
	FixModule();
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
	
	int BaseNum = Modules[0].Points.Num();
	Modules[0].Points.SetNum(NumLeftSplit + NumRightSplit + BaseNum);
	
	for (int i = 0; i < Modules[0].Points.Num(); ++i)
	{
		// Remove connection to make it by hand later so it's well aligned
		Modules[0].Points[i].Connections &= ~static_cast<int32>(ERailNodeConnection::Front);
		Modules[0].Points[i].Connections &= ~static_cast<int32>(ERailNodeConnection::Right);
		Modules[0].Points[i].Connections &= ~static_cast<int32>(ERailNodeConnection::Left);
		Modules[0].Points[i].SectionOwner = this;
		Modules[0].Points[i].RailIndex = i;
		
		if (RailsIndexSplitting.Contains(i))
		{
			Modules[0].Points[i].Connections |= static_cast<int32>(ERailNodeConnection::Splitting);
			
			if (RailsIndexSplitting[i] == ERailJunctionDirection::Right)
			{
				RightPoints.Add(&Modules[0].Points[i]);
			}
			else
			{
				LeftPoints.Add(&Modules[0].Points[i]);
			}
		}
		else
		{
			Modules[0].Points[i].Connections &= ~static_cast<int32>(ERailNodeConnection::Splitting);
		}
	}
	
	LeftModule.Points.SetNum(NumLeftSplit);
	RightModule.Points.SetNum(NumRightSplit);
}

void ARailJunction::FixModule()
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
		Point.NextPoint = NextPoint;
		
		AllSplines.Add(Spline);
	}
}

bool ARailJunction::FetchSectionData()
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

TArray<int32> ARailJunction::GetRailsSeperation()
{
	return {NumLeftSplit, Modules[Modules.Num() - 1].Points.Num(), NumRightSplit};
}

void ARailJunction::ConnectSubModule(ARailSection* RailSection, ERailJunctionDirection Direction)
{
	TArray<FRailModulePoint*> FirstModulePoints = RailSection->GetModulePoints();
	FRailModule& ModuleToConnect = Direction == ERailJunctionDirection::Left ? LeftModule : RightModule;
	
	int32 NumPoints = ModuleToConnect.Points.Num();
	
	for (int RailIndex = 0; RailIndex < NumPoints; ++RailIndex)
	{
		ModuleToConnect.Points[RailIndex] = *FirstModulePoints[RailIndex];
		ModuleToConnect.Points[RailIndex].RailIndex = RailIndex;
	}
}