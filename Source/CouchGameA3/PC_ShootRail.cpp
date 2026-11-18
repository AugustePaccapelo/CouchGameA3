// Fill out your copyright notice in the Description page of Project Settings.


#include "PC_ShootRail.h"

#include "Backend/Subsystem/CameraSubsystem.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "UI/Crosshair.h"





void APC_ShootRail::BeginPlay()
{
	Super::BeginPlay();
	
	GetGameInstance()->GetSubsystem<UCameraSubsystem>()->RegisterNewPlayerController(this);
	
}

FHitResult APC_ShootRail::CalculateLineTrace()
{
	FHitResult Hit;
	FVector2D ViewportGeo = UWidgetLayoutLibrary::GetViewportWidgetGeometry(GetWorld()).GetLocalSize();
	
	FVector2D CursorScreenPos = FVector2D(0,0);
	FVector Start = FVector(0,0,0);
	FVector End = FVector(0,0,0);
	if (HUDShootRail)
	{
		CursorScreenPos = (HUDShootRail->CrossHair->GetRenderTransform().Translation + FVector2D(HUDShootRail->CursorSize/2,(HUDShootRail->CursorSize/2)))
		/ViewportGeo* UWidgetLayoutLibrary::GetViewportSize(GetWorld());
	}
	
	UGameplayStatics::DeprojectScreenToWorld(UGameplayStatics::GetPlayerController(GetWorld(),0), CursorScreenPos, Start, End);
	
	End = Start + (End * 10000);
	FCollisionQueryParams ColisionIgnoreParam; 
	ColisionIgnoreParam.AddIgnoredActor(GetPawn());
	
		GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ChannelToShoot, ColisionIgnoreParam);
		//DrawDebugLine(GetWorld(), Start, End, FColor::Yellow, true, 50);
	return Hit;

}
