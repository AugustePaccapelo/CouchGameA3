// Fill out your copyright notice in the Description page of Project Settings.


#include "PC_ShootRail.h"

#include "Backend/CouchUtilities.h"
#include "Backend/Subsystem/CameraSubsystem.h"
#include "Backend/Subsystem/EffectSubsystem.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Split/SplitCameraSubsystem.h"
#include "UI/Crosshair.h"
#include "UI/HUDPlayer.h"
#include "GameFramework/PlayerPawn.h"


void APC_ShootRail::BeginPlay()
{
	Super::BeginPlay();
	
	GetGameInstance()->GetSubsystem<UCameraSubsystem>()->RegisterNewPlayerController(this);
	
}

FHitResult APC_ShootRail::CalculateLineTrace()
{
	FHitResult Hit;
	
	CHECK_WORLD(Hit)
	
	USplitCameraSubsystem* SplitCameraSubsystem = GetWorld()->GetSubsystem<USplitCameraSubsystem>();
	CHECK_PTR_UOBJECT(SplitCameraSubsystem, Hit)
	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	CHECK_PTR_UOBJECT(LocalPlayer, Hit)
	int32 ControllerId = LocalPlayer->GetControllerId();
	
	if (!SplitCameraSubsystem->PlayersToCamera.Contains(ControllerId))
	{
		COUCH_LOG_ERROR("Split sub sys PlayersToCamera don't contain ControllerId", true)
		return Hit;
	}
	
	int32 CameraId = SplitCameraSubsystem->PlayersToCamera[ControllerId];
	if (!SplitCameraSubsystem->SceneCapts.IsValidIndex(CameraId))
	{
		COUCH_LOG_ERROR("Split sub sys SceneCapts don't contain CameraId", true)
		return Hit;
	}
	
	USceneCaptureComponent2D* Camera = SplitCameraSubsystem->SceneCapts[CameraId];
	CHECK_PTR(Camera, Hit)
	
	FVector2D ViewportGeo = UWidgetLayoutLibrary::GetViewportWidgetGeometry(GetWorld()).GetLocalSize();
	FVector2D CursorScreenPos = FVector2D(0,0);
	FVector2D CursorScreenPosNorm = FVector2D(0,0);
	FVector Start = FVector(0,0,0);
	FVector End = FVector(0,0,0);
	FVector2D SlotSize = FVector2D(0,0);
	FVector2D SlotTranslation = FVector2D(0,0);
	
	CHECK_PTR_UOBJECT(HUDShootRail, Hit)
	CHECK_PTR_UOBJECT(HUDShootRail->CrossHair, Hit)
	CHECK_PTR_UOBJECT(HUDShootRail->SlotCrosshair, Hit)
	if (HUDShootRail->SlotCrosshair->Slots.Num() <= 0)
	{
		COUCH_LOG_ERROR("Slot list is empty", true)
		return Hit;
	}
	CHECK_PTR(HUDShootRail->SlotCrosshair->Slots[0], Hit)
	
	CursorScreenPos = (HUDShootRail->CrossHair->GetRenderTransform().Translation + FVector2D(HUDShootRail->CursorSize/2,(HUDShootRail->CursorSize/2)));
	HUDShootRail->SlotCrosshair->GetSlotGeometryAndTranslation(HUDShootRail->SlotCrosshair->Slots[0], SlotSize, SlotTranslation); 
	
	CursorScreenPosNorm = ((CursorScreenPos - SlotTranslation) / SlotSize);
	
	//ViewportGeo* UWidgetLayoutLibrary::GetViewportSize(GetWorld());
	
	UGameplayStatics::DeprojectSceneCaptureComponentToWorld(Camera, CursorScreenPosNorm, Start, End);
	
	//OLD DEPROJECT WITH CAMERA
	//UGameplayStatics::DeprojectScreenToWorld(UGameplayStatics::GetPlayerController(GetWorld(),0), CursorScreenPos, Start, End);
	
	End = Start + (End * 1000000);
	FCollisionQueryParams CollisionIgnoreParam; 
	CollisionIgnoreParam.AddIgnoredActor(GetPawn());
		GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ChannelToDetect, CollisionIgnoreParam);
		DrawDebugLine(GetWorld(), Start, End, FColor::Yellow, true, 50);
	return Hit;
}


TArray<FHitResult> APC_ShootRail::CalculateSphereTrace(FVector Position, float Radius)
{
	//FHitResult Hit;
	FCollisionShape Shape = FCollisionShape::MakeSphere(Radius);
	FQuat Rotation = FQuat(0);
	
	FCollisionQueryParams CollisionIgnoreParam; 
	CollisionIgnoreParam.AddIgnoredActor(GetPawn());
	//GetWorld()->SweepSingleByChannel(Hit, Position, Position, Rotation, ChannelToShoot, Shape, CollisionIgnoreParam);
	
	TArray<FHitResult> Hits;
	GetWorld()->SweepMultiByChannel(Hits, Position, Position, Rotation, ChannelToShoot, Shape, CollisionIgnoreParam);
	
	return Hits;
}

void APC_ShootRail::UpdateScore(float NewScore)
{
	float OldScore = PlayerScore;
	PlayerScore = FMath::Max(NewScore, 0.0f);
	
	if (PlayerScore == OldScore)
	{
		return;
	}
	
	CHECK_PTR_UOBJECT(MyPlayerPawn);
	
	UEffectSubsystem* EffectSubsystem = GetGameInstance()->GetSubsystem<UEffectSubsystem>();
	CHECK_PTR_UOBJECT(EffectSubsystem);
	
	if (PlayerScore > OldScore)
	{
		COUCH_LOG_WARNING("Player gain", true)
		EffectSubsystem->TriggerEffect(EEffects::PlayerGainScore, FVector(0), FVector(1),
			MyPlayerPawn->GetActorRotation(), MyPlayerPawn->PlayerId, MyPlayerPawn->GetRootComponent());
	}
	else
	{
		COUCH_LOG_WARNING("Player loose", true)
		EffectSubsystem->TriggerEffect(EEffects::PlayerLooseScore, MyPlayerPawn->GetActorLocation(), FVector(1),
			MyPlayerPawn->GetActorRotation(), MyPlayerPawn->PlayerId);
	}
	
	HUDShootRail->HUDPlayer->UpdateScoreText(PlayerScore);
}