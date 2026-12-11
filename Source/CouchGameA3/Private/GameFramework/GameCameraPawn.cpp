// Fill out your copyright notice in the Description page of Project Settings.


#include "GameFramework/GameCameraPawn.h"

#include "Components/SceneCaptureComponent2D.h"
#include "CouchGameA3/Backend/Subsystem/CameraSubsystem.h"
#include "Data/PlayerVariablesPrimaryDataAsset.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/GameplayStatics.h"

AGameCameraPawn::AGameCameraPawn()
{
	PrimaryActorTick.bCanEverTick = true;

	Camera = CreateDefaultSubobject<USceneCaptureComponent2D>("Camera");
}

void AGameCameraPawn::BeginPlay()
{
	Super::BeginPlay();
	GetGameInstance()->GetSubsystem<UCameraSubsystem>()->RegisterNewCamera(this);
	
	constexpr float ReferenceAspectRatio = 16.0f / 9.0f;

	int32 ViewportX;
	int32 ViewportY;

	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);

	if (!PC)
		return;

	PC->GetViewportSize(ViewportX, ViewportY);

	if (ViewportX <= 0 || ViewportY <= 0)
		return;

	const float TargetAspectRatio =
		static_cast<float>(ViewportX) / static_cast<float>(ViewportY);

	const float ReferenceVFov = 2.0f * FMath::Atan(
		FMath::Tan(FMath::DegreesToRadians(Camera->FirstPersonFieldOfView * 0.5f))
		/ ReferenceAspectRatio);

	const float NewHFov = 2.0f * FMath::Atan(
		FMath::Tan(ReferenceVFov * 0.5f) * TargetAspectRatio);

	Camera->FOVAngle = FMath::RadiansToDegrees(NewHFov);
}

void AGameCameraPawn::UpdatePhaseSpeed(int32 NewPhase)
{
	int32 PhaseIndex = FMath::Clamp(NewPhase, 0, PlayerData->MovementParameters.PhaseSpeeds.Num() - 1);
	CurrentPhaseSpeed = PlayerData->MovementParameters.PhaseSpeeds[PhaseIndex];
}