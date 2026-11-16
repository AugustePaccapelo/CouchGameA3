// Fill out your copyright notice in the Description page of Project Settings.


#include "GameFramework/PlayerPawn.h"
#include "Components/SplineComponent.h"
#include "CouchGameA3/UI/Crosshair.h"
#include "CouchGameA3/UI/HUDPlayer.h"
#include "Kismet/KismetMathLibrary.h"
#include "Rails/RailSectionSubsystem.h"

// Sets default values
APlayerPawn::APlayerPawn()
{
 	// Set this pawn to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	//TODO: Add priority for split (as the first priority) for all 3 arrays
	LeftPriority = { ERailNodeConnection::Splitting,
					ERailNodeConnection::Left,
					ERailNodeConnection::Front,
					ERailNodeConnection::HalfForward,
					ERailNodeConnection::SmallForward,
					ERailNodeConnection::Right};

	RightPriority = { ERailNodeConnection::Splitting,
					ERailNodeConnection::Right,
					ERailNodeConnection::Front,
					ERailNodeConnection::HalfForward,
					ERailNodeConnection::SmallForward,
					ERailNodeConnection::Left };

	MiddlePriority = { ERailNodeConnection::Splitting,
					ERailNodeConnection::Front,
					ERailNodeConnection::HalfForward,
					ERailNodeConnection::SmallForward,
					ERailNodeConnection::Right,
					ERailNodeConnection::Left };
}

void APlayerPawn::InputDirectionUpdate(float horizontalInput, float verticalInput)
{
	if (abs(horizontalInput) >= PlayerSettings->MovementParameters.MinInputSide) InputDirection.X = horizontalInput;
	else InputDirection.X = 0;
	
	//ChoosenDirection can only be Front, Left or Right
	if (InputDirection.X > PlayerSettings->MovementParameters.MinInputSide) ChoosenDirection = ERailNodeConnection::Right;
	else if (InputDirection.X < -PlayerSettings->MovementParameters.MinInputSide) ChoosenDirection = ERailNodeConnection::Left;
	else ChoosenDirection = ERailNodeConnection::Front;

	if (abs(verticalInput) >= PlayerSettings->MovementParameters.MinInputUpDown) InputDirection.Y = verticalInput;
	else InputDirection.Y = 0;
}

// Called when the game starts or when spawned
void APlayerPawn::BeginPlay()
{
	Super::BeginPlay();

	URailSectionSubsystem* RailSubSys = GetWorld()->GetSubsystem<URailSectionSubsystem>();
	int32 PlayerID = static_cast<APC_ShootRail*>(GetController())->GetLocalPlayer()->GetControllerId();
	SetupRailPoints(RailSubSys->FirstSection->GetModulePoints(0)[PlayerID], ERailNodeConnection::Front);
}

void APlayerPawn::HandleRespawn()
{
	//CurrentRailStartPoint->SectionOwner->GetNextRailSection()->
	bIsRespawning = false;
}

// Called every frame
void APlayerPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsRespawning)
	{
		HandleRespawn();
		return;
	}
	
	if (!IsSideJumping && CurrentRailStartPoint)
	{
		FTransform newTransform;

		float currentDistance = CurrentRailSpline->GetDistanceAlongSplineAtLocation(this->GetActorLocation(), ESplineCoordinateSpace::World);

		SplineAdvencementThisTick += PlayerSettings->MovementParameters.PhaseSpeeds[UKismetMathLibrary::Min(currentGamePhase, PlayerSettings->MovementParameters.PhaseSpeeds.Num())];
		
		//TODO: only do the movement if you are in the playing bounds
		//TODO: adapt this to work mid air for normal jump
		
		FVector Offset = GetActorLocation() - Camera->GetActorLocation();
		float BoundMin = PlayerSettings->MovementParameters.BoundMin;
		float BoundMax = PlayerSettings->MovementParameters.BoundMax;
		
		if (InputDirection.Y > PlayerSettings->MovementParameters.MinInputUpDown && Offset.X < BoundMax)
		{
			SplineAdvencementThisTick += PlayerSettings->MovementParameters.ForwardSpeed;
		}
		else if (InputDirection.Y < -PlayerSettings->MovementParameters.MinInputUpDown && Offset.X > BoundMin)
		{
			SplineAdvencementThisTick -= PlayerSettings->MovementParameters.BackwardSpeed;
		}

		SplineAdvencementThisTick *= DeltaTime;

		//Handle case where distance goes beyond the current spline lengh, so it changes to the next spline according to the input direction
		if ((currentDistance + SplineAdvencementThisTick) > CurrentRailSpline->GetSplineLength()) 
		{
			SplineAdvencementThisTick = currentDistance + SplineAdvencementThisTick - CurrentRailSpline->GetSplineLength();
			currentDistance = 0;

			SetupRailPoints(CurrentRailEndPoint, ChoosenDirection);
		}

		newTransform = CurrentRailSpline->GetTransformAtDistanceAlongSpline(currentDistance + SplineAdvencementThisTick, ESplineCoordinateSpace::World);

		//TODO: Current game zone is not adapted with the direction
		
		PlayerSettings->MovementParameters.BoundMin;
		PlayerSettings->MovementParameters.BoundMax;
		FVector Location = newTransform.GetLocation();
		Location += PosOffset;
		newTransform.SetLocation(Location);
		this->SetActorTransform(newTransform);
	}
}

bool APlayerPawn::IsInBounds()
{
	FVector Offset = GetActorLocation() - Camera->GetActorLocation();
	float BoundMin = PlayerSettings->MovementParameters.BoundMin;
	float BoundMax = PlayerSettings->MovementParameters.BoundMax;
	return (Offset.X < BoundMin) && (Offset.X > BoundMax);
}

void APlayerPawn::SetupRailPoints(FRailModulePoint* RailPoint, ERailNodeConnection Direction)
{
	TMap<ERailNodeConnection, TObjectPtr<USplineComponent>> splines = RailPoint->Splines;
	TMap<ERailNodeConnection, FRailModulePoint*> points = RailPoint->Points;

	int i = 0;
	
	bIsRespawning = true;
	
	switch (Direction)
	{
	case ERailNodeConnection::Left:
		while (i < LeftPriority.Num())
		{
			if (points.Contains(LeftPriority[i]) && splines.Contains(LeftPriority[i]))
			{
				CurrentRailSpline = splines[LeftPriority[i]];
				CurrentRailStartPoint = RailPoint;
				CurrentRailEndPoint = points[LeftPriority[i]];
				bIsRespawning = false;
				i = LeftPriority.Num();
			}
			i++;
		}

		break;
	case ERailNodeConnection::Right:
		while (i < RightPriority.Num())
		{
			if (points.Contains(RightPriority[i]) && splines.Contains(RightPriority[i]))
			{
				CurrentRailSpline = splines[RightPriority[i]];
				CurrentRailStartPoint = RailPoint;
				CurrentRailEndPoint = points[RightPriority[i]];
				bIsRespawning = false;
				i = RightPriority.Num();
			}
			i++;
		}

		break;
	default:
		while (i < MiddlePriority.Num())
		{
			if (points.Contains(MiddlePriority[i]) && splines.Contains(MiddlePriority[i]))
			{
				CurrentRailSpline = splines[MiddlePriority[i]];
				CurrentRailStartPoint = RailPoint;
				CurrentRailEndPoint = points[MiddlePriority[i]];
				bIsRespawning = false;
				i = MiddlePriority.Num();
			}
			i++;
		}

		break;
	}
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
		PC->PlayerScore -= GetScore_Implementation();
		if (PC->PlayerScore<0)
		{
			PC->PlayerScore = 0;
		}
		PC->HUDShootRail->HUDPlayer->UpdateScoreText(PC->PlayerScore);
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
