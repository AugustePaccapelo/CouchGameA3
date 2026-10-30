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
	TObjectPtr<UCameraComponent> Camera;

	// Sets default values for this pawn's properties
	AGameCameraPawn();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

};
