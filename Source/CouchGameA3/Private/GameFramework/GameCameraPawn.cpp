// Fill out your copyright notice in the Description page of Project Settings.


#include "GameFramework/GameCameraPawn.h"

#include "Components/SceneCaptureComponent2D.h"
#include "CouchGameA3/Backend/Subsystem/CameraSubsystem.h"
#include "Data/PlayerVariablesPrimaryDataAsset.h"

AGameCameraPawn::AGameCameraPawn()
{
	PrimaryActorTick.bCanEverTick = true;

	Camera = CreateDefaultSubobject<USceneCaptureComponent2D>("Camera");
}

void AGameCameraPawn::BeginPlay()
{
	Super::BeginPlay();
	GetGameInstance()->GetSubsystem<UCameraSubsystem>()->RegisterNewCamera(this);
	
}

void AGameCameraPawn::UpdatePhaseSpeed(int32 NewPhase)
{
	int32 PhaseIndex = FMath::Clamp(NewPhase, 0, PlayerData->MovementParameters.PhaseSpeeds.Num() - 1);
	CurrentPhaseSpeed = PlayerData->MovementParameters.PhaseSpeeds[PhaseIndex];
}