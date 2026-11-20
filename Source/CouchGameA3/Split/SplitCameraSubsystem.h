// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CouchGameA3/UI/SlotCrosshair.h"
#include "Data/PlayerVariablesPrimaryDataAsset.h"
#include "Subsystems/WorldSubsystem.h"
#include "SplitCameraSubsystem.generated.h"

/**
 * 
 */

class UTimelineComponent;

USTRUCT(BlueprintType)
struct FSplitInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<int32> NbRailPerScreen;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FiveParams(FOnLerp, FVector2D, OldSize, FVector2D, NewSize, FVector2D, OldTrans, FVector2D, NewTrans, int32, index);


UCLASS()
class COUCHGAMEA3_API USplitCameraSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<int32> OldNbRailPerScreen;	
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<USlotCrosshair> SlotWidget;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector2D ScreenSize;
	
	UFUNCTION(BlueprintCallable)
	void PlaceScreenOnSplit(FSplitInfo SplitInfo);
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<TObjectPtr<USceneCaptureComponent2D>> SceneCapts;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<TObjectPtr<UTextureRenderTarget2D>> RenderTargets;

	UFUNCTION(BlueprintCallable)
	void SetRenderTargets();
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FCameraParameter CameraParameters;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TMap<int32, int32> PlayersToCamera;
	
	UPROPERTY(BlueprintAssignable)
	FOnLerp OnLerp;
};