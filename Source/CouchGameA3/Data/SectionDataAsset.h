// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SectionDataAsset.generated.h"

enum class ERailNodeConnection : uint8;

USTRUCT(Blueprintable)
struct COUCHGAMEA3_API FPoint
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rails", 
		meta=(Bitmask, BitmaskEnum="/Script/CouchGameA3.ERailNodeConnection"))
	int32 Connections = 1 << 1;
	
	int32 NumEnumValues = 8;
	
	bool DoesConnectionsInclude(const ERailNodeConnection Connection) const;
	TArray<ERailNodeConnection> GetConnectionsAsArray(TArray<ERailNodeConnection> Filter, bool bFilterAsWhiteList) const;
};

USTRUCT(Blueprintable)
struct COUCHGAMEA3_API FModule
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FPoint> Points;
};

USTRUCT(Blueprintable)
struct COUCHGAMEA3_API FSectionObject
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSubclassOf<AActor> ActorClassToSpawn;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FTransform Transform;
};

USTRUCT(Blueprintable)
struct COUCHGAMEA3_API FSection
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float RandomWeight = 1.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 NumModules = 10;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 NumRails = 4;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<int32> IndexOfStartRails;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<int32> IndexOfEndRails;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FModule> Modules;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FSectionObject> Objects;
};

/**
 * 
 */
UCLASS()
class COUCHGAMEA3_API USectionDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TMap<FName, FSection> Sections;
};
