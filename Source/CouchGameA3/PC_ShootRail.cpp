// Fill out your copyright notice in the Description page of Project Settings.


#include "PC_ShootRail.h"

#include "Backend/Subsystem/CameraSubsystem.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SizeBox.h"
#include "Kismet/GameplayStatics.h"
#include "Split/SplitCameraSubsystem.h"
#include "UI/Crosshair.h"





void APC_ShootRail::BeginPlay()
{
	Super::BeginPlay();
	
	GetGameInstance()->GetSubsystem<UCameraSubsystem>()->RegisterNewPlayerController(this);
	
}

FHitResult APC_ShootRail::CalculateLineTrace()
{
	USceneCaptureComponent2D* Camera = GetWorld()->GetSubsystem<USplitCameraSubsystem>()->SceneCapts[0];
	FHitResult Hit;
	FVector2D ViewportGeo = UWidgetLayoutLibrary::GetViewportWidgetGeometry(GetWorld()).GetLocalSize();
	
	FVector2D CursorScreenPos = FVector2D(0,0);
	FVector2D CursorScreenPosNorm = FVector2D(0,0);
	FVector Start = FVector(0,0,0);
	FVector End = FVector(0,0,0);
	FVector2D SlotSize = FVector2D(0,0);
	FVector2D SlotTranslation = FVector2D(0,0);
	if (HUDShootRail)
	{
		CursorScreenPos = (HUDShootRail->CrossHair->GetRenderTransform().Translation + FVector2D(HUDShootRail->CursorSize/2,(HUDShootRail->CursorSize/2)));
		HUDShootRail->SlotCrosshair->GetSlotGeometryAndTranslation(HUDShootRail->SlotCrosshair->Slots[0], SlotSize, SlotTranslation); 
		
		CursorScreenPosNorm = ((CursorScreenPos - SlotTranslation) / SlotSize);
		
		UE_LOG(LogTemp, Warning, TEXT("Cursor : %s"), *CursorScreenPos.ToString());
		UE_LOG(LogTemp, Warning, TEXT("Size : %s"), *SlotSize.ToString());
		UE_LOG(LogTemp, Warning, TEXT("Trans : %s"), *SlotTranslation.ToString());
		UE_LOG(LogTemp, Warning, TEXT("Norm : %s"), *CursorScreenPosNorm.ToString());
		//ViewportGeo* UWidgetLayoutLibrary::GetViewportSize(GetWorld());
	}
	
	UGameplayStatics::DeprojectSceneCaptureComponentToWorld(Camera, CursorScreenPosNorm, Start, End);
	
	//OLD DEPROJECT WITH CAMERA
	//UGameplayStatics::DeprojectScreenToWorld(UGameplayStatics::GetPlayerController(GetWorld(),0), CursorScreenPos, Start, End);
	
	End = Start + (End * 10000);
	FCollisionQueryParams CollisionIgnoreParam; 
	CollisionIgnoreParam.AddIgnoredActor(GetPawn());
		GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ChannelToShoot, CollisionIgnoreParam);
		DrawDebugLine(GetWorld(), Start, End, FColor::Yellow, true, 50);
	return Hit;

}
