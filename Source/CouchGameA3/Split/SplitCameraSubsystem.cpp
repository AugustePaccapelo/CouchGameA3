// Fill out your copyright notice in the Description page of Project Settings.


#include "SplitCameraSubsystem.h"

void USplitCameraSubsystem::PlaceScreenOnSplit(FSplitInfo SplitInfo)
{
	OldNbRailPerScreen =  SplitInfo.NbRailPerScreen;
	int32 NbRailOnScreen = 0;
	for (int i = 0; i<OldNbRailPerScreen.Num(); i++)
	{
		FVector2D NewTranslation = FVector2D{0,0};
		FVector2D NewSize = FVector2D(ScreenSize.X / 4 * OldNbRailPerScreen[i], ScreenSize.Y);

		NewTranslation = FVector2D{ScreenSize.X / 4 * NbRailOnScreen,0};
		
		UE_LOG(LogTemp, Warning, TEXT("Size Screen : %s"), *ScreenSize.ToString())
		UE_LOG(LogTemp, Warning, TEXT("Size : %s"), *NewSize.ToString())
		UE_LOG(LogTemp, Warning, TEXT("Trans : %s"), *NewTranslation.ToString())
		
		NbRailOnScreen += OldNbRailPerScreen[i];
		if (SlotWidget)
		{
			UE_LOG(LogTemp, Warning, TEXT("slot good"))
			SlotWidget->UpdateSlotSizeAndTranslation(SlotWidget->Slots[i], NewSize, NewTranslation);
			
		}
	}
}
