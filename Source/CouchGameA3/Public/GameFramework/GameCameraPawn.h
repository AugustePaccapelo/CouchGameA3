// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Camera/CameraComponent.h"
#include "GameCameraPawn.generated.h"

class UPlayerVariablesPrimaryDataAsset;

UCLASS()
class COUCHGAMEA3_API AGameCameraPawn : public APawn
{
	GENERATED_BODY()

public:

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TObjectPtr < UPlayerVariablesPrimaryDataAsset> PlayerData;

	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	TObjectPtr<USceneCaptureComponent2D> Camera;

	AGameCameraPawn();
	
	virtual void BeginPlay() override;

	virtual void Tick(float DeltaTime) override;
protected :
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

};
