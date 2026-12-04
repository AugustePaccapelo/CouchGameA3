// Fill out your copyright notice in the Description page of Project Settings.


#include "RailSectionEditor.h"
#include "RailModulePointComponent.h"
#include "Rails/LevelSectionsSettings.h"
#include "Components/SplineComponent.h"
#include "Data/SectionDataAsset.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Widgets/Notifications/SNotificationList.h"

// ----- Built-In ----- \\

ARailSectionEditor::ARailSectionEditor()
{
	PrimaryActorTick.bCanEverTick = false;
	
	RefreshSettings();
	CreateDefaultObjects();
}

void ARailSectionEditor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	
	ClearSplines();
	ClearSplinesMesh();
	ClearWalls();
	
	VerifyVariables();
	SetUsedPoints();
	
	CreateSplines();
	
	for (USplineComponent* Spline : Splines)
	{
		if (IsValid(Spline))
		{
			BuildMeshForSpline(Spline);
		}
	}
	
	ShowGameplayObjects();
}

#if WITH_EDITOR
void ARailSectionEditor::PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	
	if (PropertyChangedEvent.GetPropertyName() == GET_MEMBER_NAME_CHECKED(ARailSectionEditor, bRefreshSettings) && bRefreshSettings)
	{
		bRefreshSettings = false;
		
		RefreshSettings();
		
		ShowNotification(FText::FromString("Data Refreshed"), true);
	}
	
	if (PropertyChangedEvent.GetPropertyName() == GET_MEMBER_NAME_CHECKED(ARailSectionEditor, bResetSection) && bResetSection)
	{
		bResetSection = false;
		
		ResetConnections();
	}
	
	if (PropertyChangedEvent.GetPropertyName() == GET_MEMBER_NAME_CHECKED(ARailSectionEditor, bLoadSection) && bLoadSection)
    {
    	bLoadSection = false;
    	
    	LoadSectionData();
    }
	
	if (!HasAnyFlags(RF_ClassDefaultObject) || PropertyChangedEvent.ChangeType == EPropertyChangeType::Unspecified)
	{
		return;
	}
	
	if (PropertyChangedEvent.GetPropertyName() == GET_MEMBER_NAME_CHECKED(ARailSectionEditor, bSaveSection) && bSaveSection)
	{
		bSaveSection = false;
		
		SaveToData();
	}
}
#endif

int ARailSectionEditor::GetPointIndex(int32 ModuleIndex, int32 RailIndex)
{
	return ModuleIndex * MaxNumRails + RailIndex;
}

void ARailSectionEditor::BuildSection()
{
	
}

// ----- Constructor ----- \\

FVector ARailSectionEditor::GetLocalPositionForIndex(int32 ModuleIndex, int32 RailIndex)
{
	const float ModuleLength = SectionLength / NumModules;
	
	const float AdaptedRailSpacing = MaxSectionWidth / (NumRails + 1);
	const float RailSpacing = FMath::Min(BaseRailSpacing, AdaptedRailSpacing);
	
	const float ModulePosition = ModuleLength * ModuleIndex;
	const float RailPosition = RailSpacing * (RailIndex + 1);
	
	return FVector {
		ModulePosition,
		RailPosition,
		0
	};
}

void ARailSectionEditor::RefreshSettings()
{
	LoadedSettings = GetDefault<ULevelSectionsSettings>();
	SectionLength = LoadedSettings->SectionLength * 100;
	MaxSectionWidth = LoadedSettings->MaxSectionWidth * 100;
	BaseRailSpacing = LoadedSettings->BaseRailSpacing * 100;
	MaxNumRails = LoadedSettings->MaxNumberOfRails;
	MaxNumModules = LoadedSettings->MaxNumberOfModules;
	
	RailMesh = LoadedSettings->RailMesh.LoadSynchronous();
	MeshLength = LoadedSettings->RailMeshLength;
	RailMeshAxis = LoadedSettings->RailMeshAxis;
	WallMesh = LoadedSettings->WallMesh.LoadSynchronous();
	
	VerifyVariables();
}

void ARailSectionEditor::VerifyVariables()
{
	NumRails = FMath::Clamp(NumRails, 0, LoadedSettings->MaxNumberOfRails);
	NumModules = FMath::Clamp(NumModules, 0, LoadedSettings->MaxNumberOfModules);
}

void ARailSectionEditor::CreateDefaultObjects()
{
	RootSceneComp = CreateDefaultSubobject<USceneComponent>("RootComponent");
	SetRootComponent(RootSceneComp);
	
	PointContainer = CreateDefaultSubobject<USceneComponent>("PointContainer");
	PointContainer->SetupAttachment(RootComponent);
	
	SplinesContainer = CreateDefaultSubobject<USceneComponent>("SplinesContainer");
	SplinesContainer->SetupAttachment(RootComponent);
	
	SplinesMeshContainer = CreateDefaultSubobject<USceneComponent>("SplinesMeshContainer");
	SplinesMeshContainer->SetupAttachment(RootComponent);
	
	ObjectsContainer = CreateDefaultSubobject<USceneComponent>("ObjectsContainer");
	ObjectsContainer->SetupAttachment(RootComponent);
	
	WallsContainer = CreateDefaultSubobject<USceneComponent>("WallsContainer");
	WallsContainer->SetupAttachment(RootComponent);
	
	CreateDefaultPoints();
}

void ARailSectionEditor::CreateDefaultPoints()
{
	for (int ModuleIndex = 0; ModuleIndex < MaxNumModules; ++ModuleIndex)
	{
		TArray<URailModulePointComponent*> ModulePoints;
		
		for (int RailIndex = 0; RailIndex < MaxNumRails; ++RailIndex)
		{
			FVector PointPos = GetLocalPositionForIndex(ModuleIndex, RailIndex);
			FName CompName = FName(*FString::Printf(TEXT("Point_Module_%d_Rail_%d"), 
				ModuleIndex, RailIndex));
			URailModulePointComponent* PointComp = CreateDefaultSubobject<URailModulePointComponent>(CompName);
			ModulePoints.Add(PointComp);
			PointComp->SetupAttachment(PointContainer);
			
			PointComp->SetRelativeLocation(PointPos);
		}
		
		Points.Append(ModulePoints);
	}
}

// ----- OnConstruction ----- \\

void ARailSectionEditor::SetUsedPoints()
{
	for (int ModuleIndex = 0; ModuleIndex < MaxNumModules; ++ModuleIndex)
	{
		for (int RailIndex = 0; RailIndex < MaxNumRails; ++RailIndex)
		{
			int PointIndex = ModuleIndex * MaxNumRails + RailIndex;
			Points[PointIndex]->SetIsUsed(ModuleIndex < NumModules && RailIndex < NumRails);
			Points[PointIndex]->SetRelativeLocation(GetLocalPositionForIndex(ModuleIndex, RailIndex));
		}
	}
}

void ARailSectionEditor::ClearSplines()
{
	for (USplineComponent* Spline : Splines)
	{
		if (IsValid(Spline))
		{
			Spline->DestroyComponent();
		}
	}
	
	Splines.Empty();
}

void ARailSectionEditor::ClearSplinesMesh()
{
	for (USplineMeshComponent* SplineMesh : SplineMeshes)
	{
		if (IsValid(SplineMesh))
		{
			SplineMesh->DestroyComponent();
		}
	}
	
	SplineMeshes.Empty();
}

void ARailSectionEditor::ClearWalls()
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

void ARailSectionEditor::CreateSplines()
{
	for (int ModuleIndex = 0; ModuleIndex < MaxNumModules; ++ModuleIndex)
	{
		if (ModuleIndex >= NumModules)
		{
			break;
		}
		
		for (int RailIndex = 0; RailIndex < MaxNumRails; ++RailIndex)
		{
			if (RailIndex >= NumRails)
			{
				break;
			}
			
			int PointIndex = ModuleIndex * MaxNumRails + RailIndex;
			
			TArray<ERailNodeConnection> Connections = Points[PointIndex]->Infos.GetConnectionsAsArray(
			{
				ERailNodeConnection::Left,
				ERailNodeConnection::Front,
				ERailNodeConnection::Right
			});
			
			for (ERailNodeConnection Connection : Connections)
			{
				if (!RailsIndexChanges.Contains(Connection))
				{
					continue;
				}
				
				int NextRailIndex = RailIndex + RailsIndexChanges[Connection];
				
				if (NextRailIndex < 0 || NextRailIndex >= NumRails)
				{
					continue;
				}
				
				CreateSplineBetweenPoint(
					ModuleIndex, RailIndex, 
					ModuleIndex+1, NextRailIndex);
			}
			
			// Uncomplete directions
			
			TArray<ERailNodeConnection> NodesConnection = Points[PointIndex]->Infos.GetConnectionsAsArray({
				ERailNodeConnection::HalfForward,
				ERailNodeConnection::SmallForward,
			});
			
			CreateSplinePerUnlinkedConnection(Points[PointIndex], NodesConnection, ModuleIndex, RailIndex);
			
			// Walls
			
			TArray<ERailNodeConnection> Walls = Points[PointIndex]->Infos.GetConnectionsAsArray({
				ERailNodeConnection::WallLeft,
				ERailNodeConnection::WallRight,
			});
			
			CreateWalls(Points[PointIndex], Walls, ModuleIndex, RailIndex);
		}
	}
}

void ARailSectionEditor::CreateSplineBetweenPoint(int StartModuleIndex, int StartRailIndex, int EndModuleIndex, int EndRailIndex)
{
	FName CompName = FName(*FString::Printf(TEXT("Spline_%d"), Splines.Num()));
	USplineComponent* Spline = CreateSplineComponent(CompName);
	
	if (!Spline)
	{
		UE_LOG(LogTemp, Error, TEXT("Spline created is null."))
		return;
	}
	
	FVector StartPos = GetLocalPositionForIndex(StartModuleIndex, StartRailIndex);
	FVector EndPos = GetLocalPositionForIndex(EndModuleIndex, EndRailIndex);
	
	SetSplinePointValues(StartPos, EndPos, Spline);
}

void ARailSectionEditor::CreateSplinePerUnlinkedConnection(URailModulePointComponent* Point, TArray<ERailNodeConnection> Directions, int32 ModuleIndex, int32 RailIndex)
{
	FVector StartPos = GetLocalPositionForIndex(ModuleIndex, RailIndex);
	
	for (ERailNodeConnection Connection : Directions)
	{
		FName CompName = FName(*FString::Printf(TEXT("Module_%d_Rail_%d_Direction_%d"), 
			ModuleIndex, RailIndex, static_cast<int32>(Connection)));
		USplineComponent* Spline = CreateSplineComponent(CompName);
		
		FVector NextPointPos = GetLocalPositionForIndex(ModuleIndex + 1, RailIndex);
		FVector Offset = (NextPointPos - StartPos) * ConnectionsRatios[Connection];
		FVector EndPos = StartPos + Offset;
		
		SetSplinePointValues(StartPos, EndPos, Spline);
	}
}

void ARailSectionEditor::CreateWalls(URailModulePointComponent* Point, TArray<ERailNodeConnection> Walls, int32 ModuleIndex, int32 RailIndex)
{
	FVector PointPos = GetLocalPositionForIndex(ModuleIndex, RailIndex);
	FVector NextFrontPointPos = GetLocalPositionForIndex(ModuleIndex + 1, RailIndex);
	FVector NextRightPointPos = GetLocalPositionForIndex(ModuleIndex, RailIndex + 1);
	
	for (ERailNodeConnection Wall : Walls)
	{
		float Dir = Wall == ERailNodeConnection::WallLeft ? -1.0f : 1.0f;
		
		FVector WallPos = PointPos + (NextFrontPointPos - PointPos) * 0.5f + (NextRightPointPos - PointPos) * Dir * 0.5f;
		
		FName CompName = FName(*FString::Printf(TEXT("Module_%d_Rail_%d_Direction_%d"), 
			ModuleIndex, RailIndex, static_cast<int32>(Wall)));
		UStaticMeshComponent* WallComp = CreateWallMeshComponent(CompName);
		
		WallComp->SetRelativeLocation(WallPos);
	}
}

void ARailSectionEditor::SetSplinePointValues(FVector StartPos, FVector EndPos, USplineComponent* Spline)
{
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

USplineComponent* ARailSectionEditor::CreateSplineComponent(FName ComponentName)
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
	
	Splines.Add(Spline);
	
	return Spline;
}

UStaticMeshComponent* ARailSectionEditor::CreateWallMeshComponent(FName ComponentName)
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
	
	Wall->SetupAttachment(SplinesContainer);
	Wall->CreationMethod = EComponentCreationMethod::Instance;
	AddInstanceComponent(Wall);
	Wall->RegisterComponent();
	Wall->SetStaticMesh(WallMesh);
	
	WallMeshes.Add(Wall);
	
	return Wall;
}

void ARailSectionEditor::BuildMeshForSpline(const USplineComponent* Spline)
{
	if (!IsValid(Spline) || !IsValid(RailMesh))
	{
		return;
	}
	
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
		
		NewMesh->SetupAttachment(SplinesMeshContainer);
		NewMesh->SetMobility(EComponentMobility::Movable);
		NewMesh->SetStaticMesh(RailMesh);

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

		SplineMeshes.Add(NewMesh);
	}
}

void ARailSectionEditor::ShowGameplayObjects()
{
	if (!GetWorld())
	{
		return;
	}
	
	FlushPersistentDebugLines(GetWorld());
	
	for (FSectionObject Obj : GameplayObjects)
	{
		DrawDebugSphere(GetWorld(), Obj.Transform.GetLocation(), 50.0f,
			8, FColor::Black, true, 0.0f, 0, 5.0f);
	}
}

// Utilities

void ARailSectionEditor::ShowNotification(
	const FText& Message,
	bool bSuccess)
{
#if WITH_EDITOR

	FNotificationInfo Info(Message);

	Info.ExpireDuration = 3.0f;
	Info.FadeOutDuration = 1.0f;
	Info.bFireAndForget = true;
	Info.bUseSuccessFailIcons = true;

	TSharedPtr<SNotificationItem> Notification =
		FSlateNotificationManager::Get().AddNotification(Info);

	if (Notification.IsValid())
	{
		Notification->SetCompletionState(
			bSuccess
			? SNotificationItem::CS_Success
			: SNotificationItem::CS_Fail
		);
	}

#endif
}

void ARailSectionEditor::ResetConnections()
{
	NumModules = 5;
	NumRails = 4;
	
	for (URailModulePointComponent* Point : Points)
	{
		Point->Infos.Connections = static_cast<int>(ERailNodeConnection::Front);
	}
	
	ClearSplines();
	ClearSplinesMesh();
	ClearWalls();
	
	GameplayObjects.Empty();
	
	ShowNotification(FText::FromString("Section reset."), true);
}

void ARailSectionEditor::SaveToData()
{
	if (!DataAsset)
	{
		ShowNotification(FText::FromString("Failed to save, data given is null."), false);
		return;
	}
	
	USectionDataAsset* Asset = LoadObject<USectionDataAsset>(
		nullptr, DataAsset.GetPath()
		);
	
	if (!Asset)
	{
		ShowNotification(FText::FromString("Failed to save, data could not been loaded."), false);
		return;
	}
	
	Asset->Modify();
	
	FSection Section;
	Section.NumModules = NumModules;
	Section.NumRails = NumRails;
	
	for (int ModuleIndex = 0; ModuleIndex < NumModules; ++ModuleIndex)
	{
		FModule Module;
		
		for (int RailIndex = 0; RailIndex < NumRails; ++RailIndex)
		{
			FPoint Point;
			Point.Connections = Points[GetPointIndex(ModuleIndex, RailIndex)]->Infos.Connections;
			Module.Points.Add(Point);
			
			if (Point.Connections != 0)
			{
				if (ModuleIndex == 0)
				{
					Section.IndexOfStartRails.Add(RailIndex);
				}
				else if (ModuleIndex == NumModules - 1)
				{
					TArray<ERailNodeConnection> Filter = {
						ERailNodeConnection::Front,
						ERailNodeConnection::Left,
						ERailNodeConnection::Right
					};
					TArray<ERailNodeConnection> ConnectionResult = Point.GetConnectionsAsArray(Filter, true);
					
					for (ERailNodeConnection Connection : ConnectionResult)
					{
						int NewRailIndex = RailsIndexChanges[Connection] + RailIndex;
						if (NewRailIndex < 0 || NewRailIndex >= NumRails || Section.IndexOfEndRails.Contains(NewRailIndex))
						{
							continue;
						}
						
						Section.IndexOfEndRails.Add(NewRailIndex);
					}
				}
			}
		}
		
		Section.Modules.Add(Module);
	}
	
	Section.RandomWeight = RandomWeight;
	
	Section.Objects = GameplayObjects;

	const FVector FirstPoint = GetLocalPositionForIndex(0, 0);

	for (FSectionObject& GameObj : Section.Objects)
	{
		FTransform ObjTransform = GameObj.Transform;

		FVector Pos = ObjTransform.GetLocation();
		Pos -= FirstPoint;

		ObjTransform.SetLocation(Pos);
		GameObj.Transform = ObjTransform;
	}
	
	if (Asset->Sections.Contains(SectionName))
	{
		Asset->Sections[SectionName] = Section;
	}
	else
	{
		Asset->Sections.Add(SectionName, Section);
	}
	
	Asset->MarkPackageDirty();
	
	ShowNotification(FText::FromString("Section saved."), true);
}

void ARailSectionEditor::LoadSectionData()
{
	if (!DataAsset || !DataAsset->Sections.Contains(SectionName))
	{
		ShowNotification(FText::FromString("Load failed. Data is null or does not contain SectionName."), false);
		return;	
	}
	
	FSection SectionToLoad = DataAsset->Sections[SectionName];
	NumModules = SectionToLoad.NumModules;
	NumRails = SectionToLoad.NumRails;
	
	for (int ModuleIndex = 0; ModuleIndex < NumModules; ++ModuleIndex)
	{
		for (int RailIndex = 0; RailIndex < NumRails; ++RailIndex)
		{
			int PointIndex = GetPointIndex(ModuleIndex, RailIndex);
			Points[PointIndex]->Infos.Connections = SectionToLoad.Modules[ModuleIndex].Points[RailIndex].Connections;
		}
	}
	
	RandomWeight = SectionToLoad.RandomWeight;
	
	GameplayObjects = SectionToLoad.Objects;
	
	const FVector FirstPoint = GetLocalPositionForIndex(0, 0);
	
	for (FSectionObject& GameObj : GameplayObjects)
	{
		FTransform ObjTransform = GameObj.Transform;

		FVector Pos = ObjTransform.GetLocation();
		Pos += FirstPoint;

		ObjTransform.SetLocation(Pos);
		GameObj.Transform = ObjTransform;
	}

	ShowNotification(FText::FromString("Section loaded."), true);
}