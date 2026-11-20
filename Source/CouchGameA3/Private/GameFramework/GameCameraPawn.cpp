// Fill out your copyright notice in the Description page of Project Settings.


#include "GameFramework/GameCameraPawn.h"

#include "Components/SceneCaptureComponent2D.h"
#include "CouchGameA3/Backend/Subsystem/CameraSubsystem.h"

// Sets default values
AGameCameraPawn::AGameCameraPawn()
{
 	// Set this pawn to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	Camera = CreateDefaultSubobject<USceneCaptureComponent2D>("Camera");
}

// Called when the game starts or when spawned
void AGameCameraPawn::BeginPlay()
{
	Super::BeginPlay();
	GetGameInstance()->GetSubsystem<UCameraSubsystem>()->RegisterNewCamera(this);
	
}

// Called every frame
void AGameCameraPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

// Called to bind functionality to input
void AGameCameraPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}

