// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Components/SplineMeshComponent.h"
#include "LevelSectionsSettings.generated.h"

class ATunnelActor;
class ARailMerge;
class URailSectionsDataAsset;
class USectionDataAsset;
class ARailJunction;
class ARailSection;

USTRUCT(BlueprintType)
struct FPhaseInfo
{
	GENERATED_BODY()
	
	UPROPERTY(Config, BlueprintReadWrite, EditAnywhere)
	int32 Size = 1;
	UPROPERTY(Config, BlueprintReadWrite, EditAnywhere)
	TSoftObjectPtr<USectionDataAsset> SectionsData;
	UPROPERTY(Config, BlueprintReadWrite, EditAnywhere)
	TMap<TSubclassOf<ATunnelActor>, float> Tunnels;
};

USTRUCT(BlueprintType)
struct FRailLevelInfo
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TArray<FPhaseInfo> Phases;
};

/**
 * 
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Level Sections"))
class COUCHGAMEA3_API ULevelSectionsSettings : public UDeveloperSettings
{
	GENERATED_BODY()
	
public:
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Sections")
	TEnumAsByte<ECollisionChannel> RailChannel;
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Sections")
	TEnumAsByte<ECollisionChannel> RailWallChannel;
	
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Sections|Sizes")
	float SectionLength;
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Sections|Sizes")
	float MaxSectionWidth;
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Sections|Sizes")
	float BaseRailSpacing;
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Sections|Sizes")
	int MaxNumberOfRails = 4;
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Sections|Sizes")
	int MaxNumberOfModules = 15;
	
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Sections|Asset")
	TSoftObjectPtr<UStaticMesh> RailMesh;
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Sections|Asset")
	TSoftObjectPtr<UStaticMesh> StartRailMesh;
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Sections|Asset")
	float RailMeshLength;
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Sections|Asset")
	TEnumAsByte<ESplineMeshAxis::Type> RailMeshAxis;
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Sections|Asset")
	TSoftObjectPtr<UStaticMesh> WallMesh;
	
	UPROPERTY(Config, BlueprintReadWrite, EditAnywhere, Category = "Sections|LevelDesign")
	TMap<FName, FRailLevelInfo> Levels;
	
	UPROPERTY(Config, EditAnywhere, Category = "Sections|Decors")
	FVector RailsOffset = FVector::ZeroVector;
	UPROPERTY(Config, EditAnywhere, Category = "Sections|Decors")
	FVector StartRailsOffset = FVector::ZeroVector;
};