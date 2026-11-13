// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Shootable.h"
#include "GameFramework/Pawn.h"
#include "..\Data\PlayerVariablesPrimaryDataAsset.h"
#include "Components/SplineComponent.h"
#include "../Rails/RailSection.h"
#include "PlayerPawn.generated.h"

class UPlayerVariablesPrimaryDataAsset;
struct FRailModulePoint;

UCLASS()
class COUCHGAMEA3_API APlayerPawn : public APawn, public IShootable
{
	GENERATED_BODY()

public:

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<USplineComponent> CurrentRailSpline;

	TObjectPtr<FRailModulePoint> CurrentRailStartPoint;
	TObjectPtr<FRailModulePoint> CurrentRailEndPoint;

	UPROPERTY()
	TArray<ERailNodeConnection> LeftPriority;
	UPROPERTY()
	TArray<ERailNodeConnection> RightPriority;
	UPROPERTY()
	TArray<ERailNodeConnection> MiddlePriority;

	UPROPERTY(EditAnywhere)
	TObjectPtr<UPlayerVariablesPrimaryDataAsset> PlayerSettings;

	FVector2D InputDirection;
	ERailNodeConnection ChoosenDirection;
	float SplineAdvencementThisTick;
	bool IsSideJumping;
	int currentGamePhase;

	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<AGameCameraPawn> Camera;
	UPROPERTY(EditAnywhere)
	FVector PosOffset = FVector::ZeroVector;
	bool bIsRespawning = false;
	
	// Sets default values for this pawn's properties
	APlayerPawn();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	
public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	UFUNCTION(BlueprintCallable)
	virtual void InputDirectionUpdate(float horizontalInput, float verticalInput);

	virtual float GetScore_Implementation() override;
	
	virtual void BehaviorOnHit_Implementation(bool& GiveScore, float& ScoreToGive) override;

	virtual void SetupRailPoints(FRailModulePoint* RailPoint, ERailNodeConnection Direction);
	
	UFUNCTION(BlueprintCallable)
	void TimerIntangible();
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	bool bIsIntangible;
	
	virtual void HandleRespawn();
	virtual bool IsInBounds();
};