// Fill out your copyright notice in the Description page of Project Settings.


#include "RailSection.h"

#include "LevelSectionsSettings.h"
#include "Backend/CouchUtilities.h"
#include "Components/SplineComponent.h"
#include "Components/SplineMeshComponent.h"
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
			if (DoesConnectionsInclude(Connection) && !Filter.Contains(Connection))
			{
				Result.Add(Connection);
			}
		}
	}
	
	return Result;
}

ERailNodeConnection FRailModulePoint::FindConnectionOfSpline(USplineComponent* Spline)
{
	for (TPair<ERailNodeConnection, USplineComponent*> SplineConnection : Splines)
	{
		if (SplineConnection.Value == Spline)
		{
			return SplineConnection.Key;
		}
	}
	
	return ERailNodeConnection::None;
}

FVector FRailModulePoint::GetWorldPosition() const
{
	if (!IsValid(SectionOwner))
	{
		return PointPosition;
	}
	
	return SectionOwner->GetTransform().TransformPosition(PointPosition);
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
	
	SplinesContainer = CreateDefaultSubobject<USceneComponent>("RailSplineTreeContainer");
	SplinesContainer->SetupAttachment(RootComponent);
	SplinesMeshContainer = CreateDefaultSubobject<USceneComponent>("SplinesMeshContainer");
	SplinesMeshContainer->SetupAttachment(RootComponent);
	WallsContainer = CreateDefaultSubobject<USceneComponent>("WallsContainer");
	WallsContainer->SetupAttachment(RootComponent);
}

void ARailSection::BeginPlay()
{
	Super::BeginPlay();
	
	FetchDevSettings();
}

// ----- Editor ----- \\

#if WITH_EDITOR
void ARailSection::PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
}
#endif

// ----- Others ----- \\

void ARailSection::FetchDevSettings()
{
	const ULevelSectionsSettings* LoadedSettings = GetDefault<ULevelSectionsSettings>();
	SectionLength = LoadedSettings->SectionLength * 100;
	MaxSectionWidth = LoadedSettings->MaxSectionWidth * 100;
	BaseRailSpacing = LoadedSettings->BaseRailSpacing * 100;
	MaxNumRails = LoadedSettings->MaxNumberOfRails;
	MaxNumModules = LoadedSettings->MaxNumberOfModules;
	
	RailMesh = LoadedSettings->RailMesh.LoadSynchronous();
	StartRailMesh = LoadedSettings->StartRailMesh.LoadSynchronous();
	MeshLength = LoadedSettings->RailMeshLength;
	RailMeshAxis = LoadedSettings->RailMeshAxis;
	WallMesh = LoadedSettings->WallMesh.LoadSynchronous();
	RailChannel = LoadedSettings->RailChannel;
	RailWallChannel = LoadedSettings->RailWallChannel;
	
	StartRailOffset = LoadedSettings->StartRailsOffset;
}

void ARailSection::GiveSectionData(FSection NewSection)
{
	SectionData = NewSection;
	UpdateSectionData();
}

void ARailSection::UpdateSectionData()
{
	NumModules = SectionData.NumModules;
	NumRails = SectionData.NumRails;
	
	PrepareArrays();
	
	for (int ModuleIndex = 0; ModuleIndex < NumModules; ++ModuleIndex)
	{
		const FModule& ModuleData = SectionData.Modules[ModuleIndex];
		int NumRailData = ModuleData.Points.Num();
		FRailModule& Module = Modules[ModuleIndex];
		int NumRailInstance = Module.Points.Num();
		Module.StartRails.Empty();
		Module.EndRails.Empty();
		
		for (int RailIndex = 0; RailIndex < NumRailData && RailIndex < NumRailInstance; ++RailIndex)
		{
			FRailModulePoint& Point = Module.Points[RailIndex];
			Point.Connections = ModuleData.Points[RailIndex].Connections;
			Point.RailIndex = RailIndex;
			
			if (Point.Connections != 0)
			{
				Module.StartRails.AddUnique(RailIndex);
			}
			
			TArray<ERailNodeConnection> Filter = {
				ERailNodeConnection::Front,
				ERailNodeConnection::Left,
				ERailNodeConnection::Right
			};
			TArray<ERailNodeConnection> ConnectionResult = Point.GetConnectionsAsArray(Filter, true);
					
			for (ERailNodeConnection Connection : ConnectionResult)
			{
				int NewRailIndex = RailsIndexChanges[Connection].RailIndexChange + RailIndex;
				
				if (NewRailIndex < 0 || NewRailIndex >= NumRails)
				{
					continue;
				}

				Module.EndRails.AddUnique(NewRailIndex);
			}
		}
	}
}

FVector ARailSection::GetLocalPositionForIndex(int32 ModuleIndex, int32 RailIndex)
{
	const float ModuleLength = SectionLength / NumModules;
	const int NumRailAtIndex = Modules[FMath::Clamp(ModuleIndex, 0, Modules.Num()-1)].Points.Num();
	
	const float AdaptedRailSpacing = MaxSectionWidth / (NumRailAtIndex + 1);
	const float RailSpacing = FMath::Min(BaseRailSpacing, AdaptedRailSpacing);
	
	const float RailStart = (RailSpacing * (-NumRailAtIndex + 1)) / 2.0f;
	
	const float ModulePosition = ModuleLength * ModuleIndex;
	const float RailPosition = RailStart + RailSpacing * (RailIndex);
	
	return FVector {
		ModulePosition,
		RailPosition,
		0
	};
}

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
			if (!RailsIndexChanges.Contains(PointPair.Key))
			{
				continue;
			}
			
			int32 ConnectedRailIndex = RailIndex + RailsIndexChanges[PointPair.Key].RailIndexChange;
			if (ConnectedRailIndex < 0 || ConnectedRailIndex >= RailSection->Modules[0].Points.Num())
			{
				continue;
			}
			
			Point.Points[PointPair.Key] = &RailSection->Modules[0].Points[ConnectedRailIndex];
		}
		
		if (RailSection->Modules[0].Points.IsValidIndex(RailIndex))
		{
			Point.NextPoint = &RailSection->Modules[0].Points[RailIndex];
		}
	}
	
	RailSection->GivePreviousRailSection(this);
	GiveNextRailSection(RailSection);
	
	if (!bIsFirstModuleStartBuild)
	{
		BuildStartRailsOfModule(0);
	}
}

void ARailSection::PrepareArrays()
{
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
}

void ARailSection::SetSplinePointValues(FVector StartPos, FVector EndPos, USplineComponent* Spline)
{
	if (!Spline)
	{
		UE_LOG(LogTemp, Error, TEXT("Spline is null."))
		return;
	}
	
	FVector SplineTangent = FVector::ForwardVector * FVector::Distance(StartPos, EndPos);
	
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
	for (int ModuleIndex = 0; ModuleIndex < Modules.Num(); ++ModuleIndex)
	{
		for (int RailIndex = 0; RailIndex < Modules[ModuleIndex].Points.Num(); ++RailIndex)
		{
			FVector PointPos = GetLocalPositionForIndex(ModuleIndex, RailIndex);
			
			FRailModulePoint& Point = Modules[ModuleIndex].Points[RailIndex];
			Point.PointPosition = PointPos;
		}
	}
	
	LastPointsPos.Empty();
	
	int LastModuleIndex = Modules.Num() - 1;
	if (LastModuleIndex < 0)
	{
		UE_LOG(LogTemp, Error, TEXT("ModuleIndex < 0."))
		return;
	}
	
	int NumRail = Modules[LastModuleIndex].Points.Num();
	for (int RailIndex = 0; RailIndex < NumRail; ++RailIndex)
	{
		LastPointsPos.Add(GetLocalPositionForIndex(LastModuleIndex+1, RailIndex));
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

void ARailSection::CreateSplinePerUnlinkedConnection(FRailModulePoint& Point, TArray<ERailNodeConnection> Directions, int32 ModuleIndex, int32 RailIndex)
{
	FVector StartPos = Point.PointPosition;
	
	for (ERailNodeConnection Connection : Directions)
	{
		FName CompName = FName(*FString::Printf(TEXT("Module_%d_Rail_%d_Direction_%d"), 
			ModuleIndex, RailIndex, static_cast<int32>(Connection)));
		USplineComponent* Spline = CreateSplineComponent(CompName);
		
		FVector NextPointPos = GetLocalPositionForIndex(ModuleIndex + 1, RailIndex);
		FVector Offset = (NextPointPos - StartPos) * ConnectionsRatios[Connection];
		
		SetSplinePointValues(StartPos, StartPos + Offset, Spline);
		
		Point.Splines.Add(Connection, Spline);
		Point.Points.Add(Connection, nullptr);
		
		AllSplines.Add(Spline);
	}
}

void ARailSection::CreateWalls(FRailModulePoint& Point, TArray<ERailNodeConnection> Walls, int32 ModuleIndex, int32 RailIndex)
{
	FVector PointPos = GetLocalPositionForIndex(ModuleIndex, RailIndex);
	FVector NextFrontPointPos = GetLocalPositionForIndex(ModuleIndex + 1, RailIndex);
	FVector NextRightPointPos = GetLocalPositionForIndex(ModuleIndex, RailIndex + 1);
	
	for (ERailNodeConnection Wall : Walls)
	{
		float Dir;
		
		if (Wall == ERailNodeConnection::WallLeft)
		{
			Dir = -1.0f;
			
			if (Point.DoesConnectionsInclude(ERailNodeConnection::Left) || (Point.LeftPoint && Point.LeftPoint->DoesConnectionsInclude(ERailNodeConnection::Right)))
			{
				continue;
			}
		}
		else
		{
			Dir = 1.0f;
			
			if (Point.DoesConnectionsInclude(ERailNodeConnection::Right) || (Point.RightPoint && Point.RightPoint->DoesConnectionsInclude(ERailNodeConnection::Left)))
			{
				continue;
			}
		}
		
		FVector DiffPosToFront = (NextFrontPointPos - PointPos);
		FVector DiffPosToRight = (NextRightPointPos - PointPos);
		FVector WallPos = PointPos + DiffPosToFront * 0.5f + DiffPosToRight * Dir * 0.5f;
		
		FName CompName = FName(*FString::Printf(TEXT("Module_%d_Rail_%d_Direction_%d"), 
			ModuleIndex, RailIndex, static_cast<int32>(Wall)));
		UStaticMeshComponent* WallComp = CreateWallMeshComponent(CompName);
		
		WallComp->bUseDefaultCollision = true;
		WallComp->UpdateCollisionFromStaticMesh();
		
		WallComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		WallComp->SetCollisionObjectType(RailWallChannel);
		WallComp->SetCollisionResponseToAllChannels(ECR_Ignore);
		WallComp->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
		WallComp->SetGenerateOverlapEvents(true);
		
		WallComp->SetRelativeLocation(WallPos);
	}
}

void ARailSection::CreateSplines()
{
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
			
			// Uncomplete directions
			
			TArray<ERailNodeConnection> NodesConnection = ExposedPoint.GetConnectionsAsArray({
				ERailNodeConnection::HalfForward,
				ERailNodeConnection::SmallForward,
			});
			
			CreateSplinePerUnlinkedConnection(ExposedPoint, NodesConnection, ModuleIndex, RailIndex);
			
			// Walls
			
			TArray<ERailNodeConnection> Walls = ExposedPoint.GetConnectionsAsArray({
				ERailNodeConnection::WallLeft,
				ERailNodeConnection::WallRight,
			});
			
			CreateWalls(ExposedPoint, Walls, ModuleIndex, RailIndex);
		}
	}
}

void ARailSection::ClearOldSplines()
{
	for (USplineComponent* Spline : AllSplines)
	{
		if (Spline)
		{
			Spline->DestroyComponent();
		}
	}
	
	AllSplines.Empty();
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

void ARailSection::ClearWalls()
{
	for (UStaticMeshComponent* WallMeshComp : WallMeshes)
	{
		if (IsValid(WallMeshComp))
		{
			WallMeshComp->DestroyComponent();
		}
	}
	
	WallMeshes.Empty();
}

void ARailSection::BuildMeshForSpline(USplineComponent* Spline)
{
	if (!IsValid(Spline) || !IsValid(RailMesh))
	{
		UE_LOG(LogTemp, Error, TEXT("Spline or spline mesh not valid."))
		return;
	}
	
	const float SplineLength = Spline->GetSplineLength();
	
	if (SplineLength <= KINDA_SMALL_NUMBER)
	{
		UE_LOG(LogTemp, Error, TEXT("Spline too small to build a mesh"))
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
		
		NewMesh->SetupAttachment(SplinesMeshContainer);
		NewMesh->SetMobility(EComponentMobility::Movable);
		NewMesh->SetStaticMesh(RailMesh);
		
		NewMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		NewMesh->SetCollisionObjectType(RailChannel);
		NewMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
		NewMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
		NewMesh->SetGenerateOverlapEvents(true);
		
		// If the asset don't use the good forward axis
		NewMesh->SetForwardAxis(RailMeshAxis, false);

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
		
		RegisterSplineMesh(NewMesh, Spline);
		
		SplinesMeshs.Add(NewMesh);
	}
}

void ARailSection::BuildSplineMeshes()
{
	if (!RailMesh)
    {
		UE_LOG(LogTemp, Error, TEXT("Spline mesh is not valid."))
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

void ARailSection::BuildStartRails()
{
	bIsFirstModuleStartBuild = false;
	
	for (int i = 0; i < NumModules; ++i)
	{
		BuildStartRailsOfModule(i);
	}
}

void ARailSection::BuildStartRailsOfModule(int32 ModuleIndex)
{
	CHECK_PTR_UOBJECT(StartRailMesh)
	
	if (ModuleIndex == 0)
	{
		if (!IsValid(PreviousRailSection))
		{
			return;
		}
		
		bIsFirstModuleStartBuild = true;
	}
	
	FRailModule& ModuleBefore = ModuleIndex == 0 ? 
		PreviousRailSection->Modules.Last() : Modules[ModuleIndex-1]; 
	
	for (int RailIndex = 0; RailIndex < NumRails; ++RailIndex)
	{
		if (!Modules[ModuleIndex].StartRails.Contains(RailIndex))
		{
			continue;
		}
		if (ModuleBefore.EndRails.Contains(RailIndex))
		{
			continue;
		}
		
		TArray<ERailNodeConnection> Connections = Modules[ModuleIndex].Points[RailIndex].GetConnectionsAsArray({}, false);
		
		USplineComponent* FirstSpline = Modules[ModuleIndex].Points[RailIndex].Splines[Connections[0]];
		
		//UStaticMeshComponent* NewMesh = NewObject<UStaticMeshComponent>(this);
		USplineMeshComponent* NewMesh = NewObject<USplineMeshComponent>(this);
		
		if (!NewMesh)
		{
			continue;
		}
		
		NewMesh->SetupAttachment(SplinesMeshContainer);
		NewMesh->SetMobility(EComponentMobility::Movable);
		NewMesh->SetStaticMesh(StartRailMesh);
		NewMesh->UpdateMesh();
		
		NewMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		NewMesh->SetCollisionObjectType(RailChannel);
		NewMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
		NewMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
		NewMesh->SetGenerateOverlapEvents(true);
		
		AddInstanceComponent(NewMesh);
		NewMesh->RegisterComponent();
		
		RegisterSplineMesh(NewMesh, FirstSpline);
		
		FVector MeshPos = GetLocalPositionForIndex(ModuleIndex, RailIndex);
		NewMesh->SetRelativeLocation(MeshPos + StartRailOffset);
		
		//StartRailsMesh.Add(NewMesh);
		SplinesMeshs.Add(NewMesh);
	}
}

void ARailSection::RegisterSplineMesh(USplineMeshComponent* SplineMesh, USplineComponent* Spline)
{
	MeshToSplines.Add(SplineMesh, Spline);
}

void ARailSection::CreateObjects()
{
	CHECK_WORLD()
	
	for (FSectionObject& SectionObj : SectionData.Objects)
	{
		FTransform ObjDataTransform = SectionObj.Transform;
		FVector Pos = ObjDataTransform.GetLocation();
		Pos = GetLocalPositionForIndex(0, 0) + Pos;
		ObjDataTransform.SetLocation(Pos);
		
		FTransform Transform = GetTransform() * ObjDataTransform;
		
		GetWorld()->SpawnActor<AActor>(SectionObj.ActorClassToSpawn, Transform);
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
	
	if (!IsValid(SplinesContainer))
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
	
	Spline->SetupAttachment(SplinesContainer);
	Spline->CreationMethod = EComponentCreationMethod::Instance;
	AddInstanceComponent(Spline);
	Spline->RegisterComponent();
	Spline->ClearSplinePoints();
	
	return Spline;
}

UStaticMeshComponent* ARailSection::CreateWallMeshComponent(FName ComponentName)
{
	if (HasAnyFlags(RF_ClassDefaultObject))
	{
		UE_LOG(LogTemp, Error,
			TEXT("CreateWallMeshComponent: called on the CDO."));
		return nullptr;
	}
	
	UWorld* World = GetWorld();
	if (!World)
	{
		UE_LOG(LogTemp, Error,
			TEXT("CreateWallMeshComponent: World is null."));
		return nullptr;
	}
	
	if (!IsValid(WallsContainer))
	{
		UE_LOG(LogTemp, Error, TEXT("RailSection : CreateWallMeshComponent : Container is null."));
		return nullptr;
	}
	
	UStaticMeshComponent* Wall = 
		NewObject<UStaticMeshComponent>(
			this,
			UStaticMeshComponent::StaticClass(),
			ComponentName,
			RF_Transactional
		);
	
	if (!IsValid(Wall))
	{
		UE_LOG(LogTemp, Error, TEXT("RailSection : CreateWallMeshComponent : Wall created is null."));
		return nullptr;
	}
	
	Wall->SetupAttachment(WallsContainer);
	Wall->CreationMethod = EComponentCreationMethod::Instance;
	AddInstanceComponent(Wall);
	Wall->RegisterComponent();
	Wall->SetStaticMesh(WallMesh);
	
	WallMeshes.Add(Wall);
	
	return Wall;
}

// ----- Others ----- \\

float ARailSection::GetSectionLength() const
{
	return SectionLength;
}

float ARailSection::GetSectionWidth() const
{
	return MaxSectionWidth;
}

ARailSection* ARailSection::GetNextRailSection()
{
	return NextRailSection;
}

void ARailSection::GiveNextRailSection(ARailSection* RailSection)
{
	NextRailSection = RailSection;
}

void ARailSection::GivePreviousRailSection(ARailSection* RailSection)
{
	PreviousRailSection = RailSection;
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
	ClearOldSplines();
	ClearOldSplineMesh();
	ClearWalls();
	UpdateSectionData();
	SetPointsPositions();
	CreateSplines();
	BuildSplineMeshes();
	BuildStartRails();
	CreateObjects();
}

USplineComponent* ARailSection::GetSplineFromSplineMesh(USplineMeshComponent* SplineMesh, int32 NumRecursions)
{
	if (!MeshToSplines.Contains(SplineMesh))
	{
		if (NumRecursions > 0 && IsValid(NextRailSection))
		{
			return NextRailSection->GetSplineFromSplineMesh(SplineMesh, NumRecursions-1);
		}
		
		return nullptr;
	}
	
	return MeshToSplines[SplineMesh];
}

void ARailSection::GetPointIndexFromLocalPos(FVector Position, int32& ModuleIndex, int32& RailIndex)
{
	const float ModuleLength = SectionLength / NumModules;
	ModuleIndex = FMath::FloorToInt(Position.X / ModuleLength);
	
	const int NumRailAtIndex = Modules[FMath::Clamp(ModuleIndex, 0, Modules.Num()-1)].Points.Num();
	const float AdaptedRailSpacing = MaxSectionWidth / (NumRailAtIndex + 1);
	const float RailSpacing = FMath::Min(BaseRailSpacing, AdaptedRailSpacing);
	const float RailStart = (RailSpacing * (-NumRailAtIndex + 1)) / 2.0f;
	
	RailIndex = FMath::FloorToInt((Position.Y - RailStart) / RailSpacing);
}

FRailModulePoint* ARailSection::GetRailModulePointFromWorldPosition(FVector WorldPosition)
{
	// Struct with infos of rails pos, spacing ect ?
	
	FVector LocalPosition = GetActorTransform().InverseTransformPosition(WorldPosition);	
	int32 ModuleIndex;
	int32 RailIndex;
	
	GetPointIndexFromLocalPos(LocalPosition, ModuleIndex, RailIndex);
	
	if (!Modules.IsValidIndex(ModuleIndex))
	{
		COUCH_LOG_ERROR("Module index not valid", false);
		return nullptr;
	}
	
	if (!Modules[ModuleIndex].Points.IsValidIndex(RailIndex))
	{
		COUCH_LOG_ERROR("Rail index not valid", false);
		return nullptr;
	}
	
	return &Modules[ModuleIndex].Points[RailIndex];
}