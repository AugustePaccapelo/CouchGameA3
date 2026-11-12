// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Shootable.h"
#include "GameFramework/Pawn.h"
#include "..\Data\PlayerVariablesPrimaryDataAsset.h"
#include "Components/SplineComponent.h"
#include "PlayerPawn.generated.h"

class UPlayerVariablesPrimaryDataAsset;
struct FRailModulePoint;
enum MyEnum;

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
	TObjectPtr<UPlayerVariablesPrimaryDataAsset> PlayerSettings;

	FVector2D InputDirection;
	float SplineAdvencementThisTick;
	bool IsSideJumping;
	int currentGamePhase;

	// Sets default values for this pawn's properties
	APlayerPawn();

	void InputDirectionUpdate(float horizontalInput, float verticalInput);

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	virtual float GetScore_Implementation() override;
	
	virtual void BehaviorOnHit_Implementation(bool& GiveScore, float& ScoreToGive) override;
	
	UFUNCTION(BlueprintCallable)
	void TimerIntangible();
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	bool bIsIntangible;

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void SetSkeletalMesh(USkeletalMesh* SkeletalMeshComponent);
};
