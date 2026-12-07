// Fill out your copyright notice in the Description page of Project Settings.


#include "CameraSubsystem.h"
#include "CoreMinimal.h"
#include "GameFramework/GameCameraPawn.h"


void UCameraSubsystem::RegisterNewCamera(AGameCameraPawn* Camera)
{
	CameraPawns.Add(Camera);
}

void UCameraSubsystem::RegisterNewPlayerController(APC_ShootRail* PlayerController)
{
	PlayerControllers.Add(PlayerController);
}

void UCameraSubsystem::UpdateCamerasSpeed(int32 NewPhase)
{
	for (AGameCameraPawn* Camera : CameraPawns)
	{
		if (Camera)
		{
			Camera->UpdatePhaseSpeed(NewPhase);
		}
	}
}