// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SlotCrosshair.generated.h"

/**
 * 
 */
UCLASS(Blueprintable)
class COUCHGAMEA3_API USlotCrosshair : public UUserWidget
{
	GENERATED_BODY()
	
public :
	// ---------- VARIABLES ---------- \\
		
	// ---------- DELEGATES ---------- \\
	
	// ---------- FUNCTIONS ---------- \\
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void GetSlotGeometryAndTranslation(FVector2D& SlotGeometry, FVector2D& Translation);
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void UpdateSlotSizeAndTranslation(FVector2D NewSize, FVector2D NewTranslation);
	
	// ----- Built-in ----- \\

	
};
