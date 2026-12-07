// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CameraSubsystem.generated.h"

class UCameraComponent;
class APC_ShootRail;
class AGameCameraPawn;

USTRUCT()
struct FCameraDeprojection
{
	GENERATED_BODY()
	
	FVector Origin;
	FVector Direction;
};

/**
 * 
 */
UCLASS()
class COUCHGAMEA3_API UCameraSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TArray<AGameCameraPawn*> CameraPawns;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TArray<APC_ShootRail*> PlayerControllers;
	
	
	UFUNCTION(BlueprintCallable)
	void RegisterNewCamera(AGameCameraPawn* Camera);
	
	UFUNCTION(BlueprintCallable)
	void RegisterNewPlayerController(APC_ShootRail* PlayerController);
	
	UFUNCTION(BlueprintCallable)
	void UpdateCamerasSpeed(int32 NewPhase);
};
