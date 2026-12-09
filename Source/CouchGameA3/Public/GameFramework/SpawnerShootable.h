// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "SpawnerShootable.generated.h"


class UShootablePrimaryDataAsset;
struct FShootableAsset;

UCLASS( Blueprintable, ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class COUCHGAMEA3_API USpawnerShootable : public UStaticMeshComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	USpawnerShootable();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="Data")
	UShootablePrimaryDataAsset* ShootableData;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip="Importance of apparition of crystals"))
	TArray<int32> CrystalWeights;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip="Probability between 0 and 1"))
	float SpawnProbability;
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	int32 GetShootableAssetByWeight();
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void CreateShootable();
};
