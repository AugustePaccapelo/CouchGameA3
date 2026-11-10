// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Data/MultiData.h"
#include "GameFramework/HUD.h"
#include "Math/Vector2D.h"
#include "HUD_Game.generated.h"

class USlotCrosshair;
class UCrosshair;
class UHUDPlayer;
/**
 * 
 */
UCLASS()
class COUCHGAMEA3_API AHUD_Game : public AHUD
{
	GENERATED_BODY()
public :
	// ---------- VARIABLES ---------- \\
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<UCrosshair> CrossHair;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<UHUDPlayer> HUDPlayer;	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<USlotCrosshair> SlotCrosshair;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float CursorSize;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<USlotCrosshair> SplitSlot;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="Data")
	FMultiParameter MultiParameter;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="Data")
	UMultiData* MultiData;
	// ---------- DELEGATES ---------- \\
	
	
	// ---------- FUNCTIONS ---------- \\
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void MoveCrossHair(FVector2D position);
	
	UFUNCTION(BlueprintCallable)
	int32 GetPlayerId();
	// ----- Built-in ----- \\

	
};
