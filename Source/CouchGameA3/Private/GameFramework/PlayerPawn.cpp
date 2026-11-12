// Fill out your copyright notice in the Description page of Project Settings.


#include "GameFramework/PlayerPawn.h"
#include "../Rails/RailSection.h"
#include "Components/SplineComponent.h"
#include "CouchGameA3/UI/Crosshair.h"
#include "CouchGameA3/UI/HUDPlayer.h"
#include "Kismet/KismetMathLibrary.h"

// Sets default values
APlayerPawn::APlayerPawn()
{
 	// Set this pawn to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

void APlayerPawn::InputDirectionUpdate(float horizontalInput, float verticalInput)
{
	if (abs(horizontalInput) >= PlayerSettings->MovementParameters.MinInputSide) InputDirection.X = horizontalInput;
	else InputDirection.X = 0;
	
	if (abs(verticalInput) >= PlayerSettings->MovementParameters.MinInputUpDown) InputDirection.Y = verticalInput;
	else InputDirection.Y = 0;
}

// Called when the game starts or when spawned
void APlayerPawn::BeginPlay()
{
	Super::BeginPlay();

}

// Called every frame
void APlayerPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	/*
	if (!IsSideJumping)
	{
		FTransform newTransform;

		float currentDistance = CurrentRailSpline->GetDistanceAlongSplineAtLocation(this->GetActorLocation(), ESplineCoordinateSpace::World);

		SplineAdvencementThisTick += PlayerSettings->MovementParameters.PhaseSpeeds[UKismetMathLibrary::Min(currentGamePhase, PlayerSettings->MovementParameters.PhaseSpeeds.Num())];
		
		//TODO: adapt this to work mid air for normal jump
		if (InputDirection.Y > 0)
		{
			SplineAdvencementThisTick += PlayerSettings->MovementParameters.ForwardSpeed;
		}
		else if (InputDirection.Y < 0)
		{
			SplineAdvencementThisTick -= PlayerSettings->MovementParameters.BackwardSpeed;
		}

		SplineAdvencementThisTick *= DeltaTime;

		//Handle case where distance goes beyond the current spline lengh, so it changes to the next spline according to the input direction
		if ((currentDistance + SplineAdvencementThisTick) > CurrentRailSpline->GetSplineLength()) 
		{
			SplineAdvencementThisTick = currentDistance + SplineAdvencementThisTick - CurrentRailSpline->GetSplineLength();

			//TODO: big switch with all input direction options, and then which new spline is here
		}

		//TODO: Make newTransform be it's new position using currentDistance + SplineAdvencementThisTick

		//TODO: clamp newTrasform according to the bounds then re-adjust transform to be on the spline
	}
	*/
}

// Called to bind functionality to input
void APlayerPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}

float APlayerPawn::GetScore_Implementation()
{
	return dynamic_cast<APC_ShootRail*>(GetController())->ScoreToLoose;
}

void APlayerPawn::BehaviorOnHit_Implementation(bool& GiveScore, float& ScoreToGive)
{
	GiveScore = false;
	ScoreToGive = 0;
	if (!bIsIntangible)
	{
		APC_ShootRail* PC = dynamic_cast<APC_ShootRail*>(GetController());
		PC->HUDShootRail->HUDPlayer->UpdateScoreText(PC->PlayerScore -= GetScore_Implementation());
		bIsIntangible = true;
		FTimerHandle ResetTimerHandle;
		PC->bCanShoot = false;
		PC->PlayerMaterial->SetScalarParameterValue("Opacity", 0.25);
		PC->HUDShootRail->CrossHair->SetCursorAlpha(0.25);
		GetWorldTimerManager().SetTimer(ResetTimerHandle, this, &APlayerPawn::TimerIntangible, PC->IntangibleTimer, false);

	}
}

void APlayerPawn::TimerIntangible()
{	
	bIsIntangible = false;
	APC_ShootRail* PC = dynamic_cast<APC_ShootRail*>(GetController());
	PC->PlayerMaterial->SetScalarParameterValue("Opacity", 1);
	PC->HUDShootRail->CrossHair->SetCursorAlpha(1);
	PC->bCanShoot = true;
}
