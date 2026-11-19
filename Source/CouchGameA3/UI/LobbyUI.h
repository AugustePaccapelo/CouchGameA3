// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "LobbyUI.generated.h"

/**
 * 
 */
UCLASS(Blueprintable)
class COUCHGAMEA3_API ULobbyUI : public UUserWidget
{
	GENERATED_BODY()
	
public : 
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TObjectPtr<UButton> BtnStart;
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void EnableStart();
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void AddPlayer();
};
