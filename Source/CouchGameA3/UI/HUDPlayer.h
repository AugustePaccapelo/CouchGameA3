// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HUDPlayer.generated.h"

/**
 * 
 */
UCLASS(Blueprintable)
class COUCHGAMEA3_API UHUDPlayer : public UUserWidget
{
	GENERATED_BODY()
public :
	// ---------- VARIABLES ---------- \\
	
	// ---------- DELEGATES ---------- \\
	
	// ---------- FUNCTIONS ---------- \\
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void UpdateScoreText(float score);
	
	// ----- Built-in ----- \\

	
};
