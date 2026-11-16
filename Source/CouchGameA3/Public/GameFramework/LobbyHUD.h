// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "LobbyHUD.generated.h"

class ULobbyUI;
/**
 * 
 */
UCLASS()
class COUCHGAMEA3_API ALobbyHUD : public AHUD
{
	GENERATED_BODY()
	
public : 
UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TObjectPtr<ULobbyUI> LobbyWidget;
};
