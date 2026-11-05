// Fill out your copyright notice in the Description page of Project Settings.


#include "PC_ShootRail.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "UI/Crosshair.h"

FHitResult APC_ShootRail::CalculateLineTrace()
{
	FHitResult Hit;
	FVector2D ViewportGeo = UWidgetLayoutLibrary::GetViewportWidgetGeometry(GetWorld()).GetLocalSize();
	FVector2D CursorScreenPos = FVector2D(0,0);
	FVector Start = FVector(0,0,0);
	FVector End = FVector(0,0,0);
	if (HUDShootRail)
	{
		CursorScreenPos = (HUDShootRail->CrossHair->RenderTransform.Translation + FVector2D(HUDShootRail->CursorSize/2,(HUDShootRail->CursorSize/2)))
		/ViewportGeo* UWidgetLayoutLibrary::GetViewportSize(GetWorld());
	}
	UGameplayStatics::DeprojectScreenToWorld(this, CursorScreenPos, Start, End);
	UE_LOG(LogTemp, Warning, TEXT("Start : %s"), *Start.ToString());
	UE_LOG(LogTemp, Warning, TEXT("End : %s"), *End.ToString());
	End = Start + (End * 10000);
	GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ChannelToShoot);
	DrawDebugLine(GetWorld(), Start, End, FColor::Yellow, true, 50);
	return Hit;
}
