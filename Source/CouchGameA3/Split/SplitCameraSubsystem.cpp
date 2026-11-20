// Fill out your copyright notice in the Description page of Project Settings.


#include "SplitCameraSubsystem.h"

#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"

void USplitCameraSubsystem::PlaceScreenOnSplit(FSplitInfo SplitInfo)
{
	OldNbRailPerScreen =  SplitInfo.NbRailPerScreen;
	int32 NbRailOnScreen = 0;
	for (int i = 0; i<OldNbRailPerScreen.Num(); i++)
	{
		FVector2D NewTranslation = FVector2D{0,0};
		FVector2D NewSize = FVector2D(ScreenSize.X / 4 * OldNbRailPerScreen[i], ScreenSize.Y);

		NewTranslation = FVector2D{ScreenSize.X / 4 * NbRailOnScreen,0};
		
		NbRailOnScreen += OldNbRailPerScreen[i];
		if (SlotWidget)
		{
			FVector2D OldS = FVector2D{0,0};
			FVector2D OldT = FVector2D{0,0};
			
			SlotWidget->GetSlotGeometryAndTranslation(SlotWidget->Slots[i], OldS, OldT);
			OnLerp.Broadcast(OldS, NewSize, OldT, NewTranslation, i);
			//SlotWidget->UpdateSlotSizeAndTranslation(SlotWidget->Slots[i], NewSize, NewTranslation);
			if (RenderTargets[i])
			{
				RenderTargets[i]->ResizeTarget(NewSize.X, NewSize.Y);
				SceneCapts[i]->FOVAngle = CameraParameters.FOVParameters[OldNbRailPerScreen[i]];
				//Deuxième version fonctionelle mais jsp qui est mieux
				//EPixelFormat PixelFormat = RenderTargets[i]->GetFormat();
				//RenderTargets[i]->InitCustomFormat(NewSize.X, NewSize.Y, PixelFormat, false);
			}
		}
	}
}

void USplitCameraSubsystem::SetRenderTargets()
{
	
	for (TObjectPtr<USceneCaptureComponent2D> SceneCapt : SceneCapts)
	{
		RenderTargets.Add(SceneCapt->TextureTarget);
	}
}
