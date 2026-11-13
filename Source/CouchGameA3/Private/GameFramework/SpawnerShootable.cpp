// Fill out your copyright notice in the Description page of Project Settings.


#include "GameFramework/SpawnerShootable.h"

#include "MeshPaintVisualize.h"
#include "CouchGameA3/Data/ShootablePrimaryDataAsset.h"
#include "Math/UnrealMathUtility.h"

// Sets default values for this component's properties
USpawnerShootable::USpawnerShootable()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}


// Called when the game starts
void USpawnerShootable::BeginPlay()
{
	Super::BeginPlay();
	CreateShootable();
	UE_LOG(LogTemp, Warning, TEXT("USpawnerShootable::BeginPlay()"));
	// ...
	
}

void USpawnerShootable::CreateShootable_Implementation()
{
	
}

// Called every frame
void USpawnerShootable::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}
int32 USpawnerShootable::GetShootableAssetByWeight_Implementation()
{
	int32 WeightSum = 0;
	for (int32 Weights: CrystalWeights)
	{
		WeightSum += Weights;
	}
	int32 RandomInt = FMath::FRandRange(0.0f, WeightSum);
	int32 SumForRand = 0;
	int32 count = 0;
	for (int32 Weights: CrystalWeights)
	{
		SumForRand += Weights;
		if (RandomInt <= SumForRand)
		{
			return count;
		}
		count ++;
	}
	return 100;
}
