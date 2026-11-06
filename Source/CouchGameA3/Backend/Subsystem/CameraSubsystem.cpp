// Fill out your copyright notice in the Description page of Project Settings.


#include "CameraSubsystem.h"
#include "CoreMinimal.h"


void UCameraSubsystem::RegisterNewCamera(AGameCameraPawn* Camera)
{
	CameraPawns.Add(Camera);
}

void UCameraSubsystem::RegisterNewPlayerController(APC_ShootRail* PlayerController)
{
	PlayerControllers.Add(PlayerController);
}
 