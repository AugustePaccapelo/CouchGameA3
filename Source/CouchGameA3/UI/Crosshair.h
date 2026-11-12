// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Crosshair.generated.h"

/**
 * 
 */
UCLASS(Blueprintable)
class COUCHGAMEA3_API UCrosshair : public UUserWidget
{
	GENERATED_BODY()
	
public :
	// ---------- VARIABLES ---------- \\
	
	// ---------- DELEGATES ---------- \\
	
	// ---------- FUNCTIONS ---------- \\
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	FVector2D GetCursorTranslation();
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void SetCursorAlpha(const float Alpha);
	// ----- Built-in ----- \\

	
};
