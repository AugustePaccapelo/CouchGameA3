// Fill out your copyright notice in the Description page of Project Settings.


#include "HUD_Game.h"

#include "InterchangeResult.h"

void AHUD_Game::MoveCrossHair_Implementation(FVector2D position)
{
	
}

int32 AHUD_Game::GetPlayerId()
{
	int32 PlayerId = GetOwningPlayerController()->GetLocalPlayer()->GetControllerId();
	UE_LOG(LogTemp, Warning, TEXT("help %d"), PlayerId);
	return PlayerId;
}