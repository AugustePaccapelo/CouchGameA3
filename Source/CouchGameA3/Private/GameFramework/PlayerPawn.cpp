// Fill out your copyright notice in the Description page of Project Settings.


#include "GameFramework/PlayerPawn.h"
#include "Components/SplineComponent.h"
#include "CouchGameA3/UI/Crosshair.h"
#include "CouchGameA3/UI/HUDPlayer.h"
#include "Kismet/KismetMathLibrary.h"
#include "..\Rails/RailSectionSubsystem.h"
#include "Backend/CouchUtilities.h"
#include "Backend/Subsystem/EffectSubsystem.h"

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

float APlayerPawn::TryJump()
{
	//if (!(CurrentRailStartPoint->Splines.Contains(ERailNodeConnection::Front))) return -PlayerSettings->MovementParameters.JumpCoolDown;
	if (CurrentDirection != ERailNodeConnection::Front && CurrentDirection != ERailNodeConnection::HalfForward
		&& CurrentDirection != ERailNodeConnection::SmallForward)
	{
		return -PlayerSettings->MovementParameters.JumpCoolDown;
	}
	
	float thisJumpDuration = 0;

	if (canJump && (PlayerState == EPlayerState::Normal || PlayerState == EPlayerState::Respawning)) //&& CurrentRailSpline == CurrentRailStartPoint->Splines[ERailNodeConnection::Front])
	{
		switch (ChoosenDirection)
		{
		case ERailNodeConnection::Left:
		case ERailNodeConnection::Right:
			if (SideJump(ChoosenDirection, false)) thisJumpDuration = PlayerSettings->MovementParameters.SideJumpDuration;
			break;
		default:
			if (NormalJump()) thisJumpDuration = PlayerSettings->MovementParameters.JumpDuration;
			break;
		}

		thisJumpDuration += PlayerSettings->MovementParameters.JumpCoolDown;
	}

	return thisJumpDuration;
}

bool APlayerPawn::NormalJump()
{
	//TODO: literally just an animation and a state change
	if (CurrentDirection != ERailNodeConnection::Front && CurrentDirection != ERailNodeConnection::HalfForward
		&& CurrentDirection != ERailNodeConnection::SmallForward)
	{
		return false;
	}
	
	StartHeight = GetActorLocation().Z;
	CurrentJumpTimer = 0;
	PlayerState = EPlayerState::NormalJumping;
	
	CHECK_PTR(EffectSubsystem, true)
	
	EffectSubsystem->TriggerEffect(EEffects::JumpStart, GetActorLocation(), 
		FRotator::ZeroRotator, PlayerId);
	
	return true;
}

bool APlayerPawn::SideJump(ERailNodeConnection jumpDirection, bool forcedMovement)
{
	if (PlayerState != EPlayerState::Normal && PlayerState != EPlayerState::Respawning) return false;
	//TODO: forcedMovement

	switch (jumpDirection)
	{
	case ERailNodeConnection::Left:
		if (CanSideJumpOnPoint(*CurrentRailStartPoint, ERailNodeConnection::Left))
		{
			PlayerState = EPlayerState::SideJumping;

			if (!CurrentRailStartPoint->DoesConnectionsInclude(CurrentDirection))
			{
				return false;
			}
			
			CHECK_PTR_UOBJECT(CurrentRailStartPoint->Splines[CurrentDirection], false)
			
			SideJumpStart = this->GetActorLocation();
			SideJumpEnd = CurrentRailStartPoint->LeftPoint->Splines[ERailNodeConnection::Front]->FindLocationClosestToWorldLocation(SideJumpStart, ESplineCoordinateSpace::World);
			SideJumpAlpha = 0;

			//Start Jump Anim

			CurrentRailSpline = CurrentRailStartPoint->LeftPoint->Splines[ERailNodeConnection::Front];
			CurrentRailEndPoint = CurrentRailStartPoint->LeftPoint->Points[ERailNodeConnection::Front];
			CurrentRailStartPoint = CurrentRailStartPoint->LeftPoint;

			return true;
		}
		else if (forcedMovement)
		{
			//send the player flying in the direction of the input (only will happen when someone lands on you)
		}
		break;
	case ERailNodeConnection::Right:
		if (CanSideJumpOnPoint(*CurrentRailStartPoint, ERailNodeConnection::Right))
		{
			PlayerState = EPlayerState::SideJumping;

			if (!CurrentRailStartPoint->DoesConnectionsInclude(CurrentDirection))
			{
				return false;
			}
			
			CHECK_PTR_UOBJECT(CurrentRailStartPoint->Splines[CurrentDirection], false)
			
			SideJumpStart = CurrentRailStartPoint->Splines[CurrentDirection]->FindLocationClosestToWorldLocation(this->GetActorLocation(), ESplineCoordinateSpace::World);
			SideJumpEnd = CurrentRailStartPoint->RightPoint->Splines[ERailNodeConnection::Front]->FindLocationClosestToWorldLocation(SideJumpStart, ESplineCoordinateSpace::World);
			SideJumpAlpha = 0;

			//Start Jump Anim

			CurrentRailSpline = CurrentRailStartPoint->RightPoint->Splines[ERailNodeConnection::Front];
			CurrentRailEndPoint = CurrentRailStartPoint->RightPoint->Points[ERailNodeConnection::Front];
			CurrentRailStartPoint = CurrentRailStartPoint->RightPoint;
			return true;
		}
		else if (forcedMovement)
		{
			//send the player flying in the direction of the input (only will happen when someone lands on you)
		}
		break;
	default:
		break;
	}
	return false;
}

void APlayerPawn::Die()
{
	bIsIntangible = true;
	PC->bCanShoot = false;
	PC->PlayerMaterial->SetScalarParameterValue("Opacity", 0.25);
	PC->HUDShootRail->CrossHair->SetCursorAlpha(0.25);

	PlayerState = EPlayerState::Dead;
	
	CHECK_PTR(EffectSubsystem)
	
	EffectSubsystem->TriggerEffect(EEffects::PlayerDie, GetActorLocation(), 
		FRotator::ZeroRotator, PlayerId);
}

void APlayerPawn::RespawnPlayer()
{
	GetWorldTimerManager().ClearTimer(RespawnTimerHandle);
	
	FindRespawnPoint();
	
	SetupRailPoints(RespawnTargetRailPoint, ERailNodeConnection::Front);
	
	PlayerState = EPlayerState::Respawning;

	if (ResetTimerHandle.IsValid())
	{
		ResetTimerHandle.Invalidate();
	}

	//GetWorldTimerManager().SetTimer(ResetTimerHandle, this, &APlayerPawn::TimerIntangible, PC->IntangibleTimer, false);
	GetWorldTimerManager().SetTimer(FinishRespawnTimerHandle, this, &APlayerPawn::FinishRespawn, PC->IntangibleTimer, false);
}

void APlayerPawn::FindRespawnPoint()
{
	RespawnTargetRailPoint = CurrentRailStartPoint;

	for (int i = 1; i < PlayerSettings->ModulesUntilRespawn; i++)
	{
		if (RespawnTargetRailPoint && RespawnTargetRailPoint->NextPoint) RespawnTargetRailPoint = RespawnTargetRailPoint->NextPoint;
		else 
		{
			RespawnTargetRailPoint = nullptr;
		}
	}

	bool canConnect = false;
	int i = 0;
	do
	{
		if (RespawnTargetRailPoint && RespawnTargetRailPoint->NextPoint) RespawnTargetRailPoint = RespawnTargetRailPoint->NextPoint;
		else
		{
			RespawnTargetRailPoint = nullptr;
		}

		//if (RespawnTargetRailPoint) break;

		if (!RespawnTargetRailPoint)
		{
			UE_LOG(LogTemp, Warning, TEXT("Respawn failed, giving up for player %d"), PlayerId);
			break;
		}
		
		TArray<ERailNodeConnection> NeededConnections = { ERailNodeConnection::Front,ERailNodeConnection::Left,ERailNodeConnection::Right };
		TArray<ERailNodeConnection> Connections = RespawnTargetRailPoint->GetConnectionsAsArray(NeededConnections, true);

		if (Connections.Num() > 0)
		{
			for (ERailNodeConnection Connection : Connections)
			{
				if (RespawnTargetRailPoint->Points[Connection]->GetConnectionsAsArray(NeededConnections, true).Num() > 0) canConnect = true;
			}
		}
		
		i++;
		if (i >= 100)
		{
			UE_LOG(LogTemp, Warning, TEXT("Too many iteration."))
			break;
		}
	} while (!canConnect);
}

void APlayerPawn::RespawnMovements(float DeltaTime)
{
	CHECK_PTR(CurrentRailStartPoint);
	
	float OutOfBoundsSpeedMod = ComputeSpeedBoundsMultiplier();
	
	FTransform newTransform;

	SplineAdvencementThisTick += PlayerSettings->MovementParameters.PhaseSpeeds[UKismetMathLibrary::Min(currentGamePhase, PlayerSettings->MovementParameters.PhaseSpeeds.Num())];

	if (InputDirection.Y > 0)
	{
		SplineAdvencementThisTick += PlayerSettings->MovementParameters.ForwardSpeed * OutOfBoundsSpeedMod;
	}
	else if (InputDirection.Y < 0)
	{
		SplineAdvencementThisTick -= PlayerSettings->MovementParameters.BackwardSpeed * OutOfBoundsSpeedMod;
	}

	SplineAdvencementThisTick *= DeltaTime;
	
	if (IsValid(CurrentRailSpline))
	{
		float currentDistance = CurrentRailSpline->GetDistanceAlongSplineAtLocation(this->GetActorLocation(), ESplineCoordinateSpace::World);

		//Handle case where distance goes beyond the current spline lengh, so it changes to the next spline according to the input direction
		while (CurrentRailSpline && (currentDistance + SplineAdvencementThisTick) > CurrentRailSpline->GetSplineLength())
		{
			SplineAdvencementThisTick = currentDistance + SplineAdvencementThisTick - CurrentRailSpline->GetSplineLength();
			currentDistance = 0;
		
			SetupRailPoints(CurrentRailEndPoint, ERailNodeConnection::Front);
		}

		if (CurrentRailSpline)
		{
			newTransform = CurrentRailSpline->GetTransformAtDistanceAlongSpline(currentDistance + SplineAdvencementThisTick, ESplineCoordinateSpace::World);
		}
	}
	else
	{
		CHECK_PTR(CurrentRailStartPoint);
		CHECK_PTR(CurrentRailEndPoint);
		
		FVector NewPos = newTransform.GetLocation();
		FVector StartToEndPoint = CurrentRailEndPoint->PointPosition - CurrentRailStartPoint->PointPosition; 
		FVector Dir = StartToEndPoint.GetSafeNormal(); 
		NewPos +=  Dir * SplineAdvencementThisTick;
		newTransform.SetLocation(NewPos);
		
		FVector PlayerToStartPoint = CurrentRailStartPoint->PointPosition - GetActorLocation();
		if (PlayerToStartPoint.SquaredLength() >= StartToEndPoint.SquaredLength())
		{
			SetupRailPoints(CurrentRailEndPoint, ERailNodeConnection::Front);
		}
	}
	
	//TODO: Current game zone is not adapted with the direction

	PlayerSettings->MovementParameters.BoundMin;
	PlayerSettings->MovementParameters.BoundMax;
	FVector Location = newTransform.GetLocation();
	Location += PosOffset;
	newTransform.SetLocation(Location);
	this->SetActorTransform(newTransform);
}

float APlayerPawn::ComputeSpeedBoundsMultiplier()
{
	float OutOfBoundsSpeedMod = 1;

	if (Camera->GetActorLocation().X + PlayerSettings->MovementParameters.BoundMin > this->GetActorLocation().X)
	{
		InputDirection.Y = 1;
		float x = ((Camera->GetActorLocation().X + PlayerSettings->MovementParameters.BoundMin) - this->GetActorLocation().X) / 100.0f;
		x = FMath::Min(x, 0);
		OutOfBoundsSpeedMod += log(1 + x) * log(1 + x) * x;
	}
	if (Camera->GetActorLocation().X + PlayerSettings->MovementParameters.BoundMax < this->GetActorLocation().X)
	{
		InputDirection.Y = -1;
		float x = (this->GetActorLocation().X - (Camera->GetActorLocation().X + PlayerSettings->MovementParameters.BoundMax)) / 100.0f;
		x = FMath::Min(x, 0);
		OutOfBoundsSpeedMod += log(1 + x) * log(1 + x) * x;
	}
	
	return OutOfBoundsSpeedMod;
}

void APlayerPawn::FinishRespawn()
{
	TimerIntangible();
	
	PlayerState = EPlayerState::Normal;
	
	SetupRailPoints(CurrentRailStartPoint, ERailNodeConnection::Front);
}

// Called when the game starts or when spawned
void APlayerPawn::BeginPlay()
{
	Super::BeginPlay();

	URailSectionSubsystem* RailSubSys = GetWorld()->GetSubsystem<URailSectionSubsystem>();
	PC = dynamic_cast<APC_ShootRail*>(GetController());
	PlayerId = PC->GetLocalPlayer()->GetControllerId();
	SetupRailPoints(RailSubSys->FirstSection->GetModulePoints(0)[PlayerId], ERailNodeConnection::Front);
	
	CachedRailSubsystem = GetWorld()->GetSubsystem<URailSectionSubsystem>();
	
	canJump = true;
	
	CHECK_PTR_UOBJECT(GetGameInstance())
	
	EffectSubsystem = GetGameInstance()->GetSubsystem<UEffectSubsystem>();
}

// Called every frame
void APlayerPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	float OutOfBoundsSpeedMod = ComputeSpeedBoundsMultiplier();

	float CurrentSpeedMod = 1;

	switch (PlayerState)
	{
	case EPlayerState::Dead:

		//TODO: respawn thingy
		//if the camera has caught up with the respawn pos then respawn

		//this->SetActorLocation({ this->GetActorLocation().X, this->GetActorLocation().Y, -1000 });
		this->SetActorLocation(Camera->GetActorLocation());

		//if (RespawnTargetRailPoint && RespawnTargetRailPoint->PointPosition.X > Camera->GetActorLocation().X)
		//{
			//RespawnPlayer();
		//}
		
		if (!GetWorldTimerManager().IsTimerActive(RespawnTimerHandle))
		{
			GetWorldTimerManager().SetTimer(RespawnTimerHandle, this, &APlayerPawn::RespawnPlayer, PlayerSettings->RespawnDelay);
		}
		

		break;
	case EPlayerState::SideJumping:

		SideJumpAlpha += DeltaTime / PlayerSettings->MovementParameters.SideJumpDuration;
		SideJumpAlpha = FMath::Clamp(SideJumpAlpha, 0, 1);
		FVector newLocation = FMath::Lerp(SideJumpStart, SideJumpEnd, SideJumpAlpha);

		this->SetActorLocation(newLocation);

		if (SideJumpAlpha >= 1) 
		{
			PlayerState = EPlayerState::Normal;
		}

		break;
	case EPlayerState::NormalJumping:
		//CurrentSpeedMod = PlayerSettings->MovementParameters.AirSpeedMod;
		HandleJump(DeltaTime);
		break;
	
	case EPlayerState::Respawning:
		RespawnMovements(DeltaTime);
		break;
		
	default:
		if (CurrentRailStartPoint && CurrentRailSpline)
		{
			FTransform newTransform;

			float currentDistance = CurrentRailSpline->GetDistanceAlongSplineAtLocation(this->GetActorLocation(), ESplineCoordinateSpace::World);

			SplineAdvencementThisTick += PlayerSettings->MovementParameters.PhaseSpeeds[UKismetMathLibrary::Min(currentGamePhase, PlayerSettings->MovementParameters.PhaseSpeeds.Num())];

			if (InputDirection.Y > 0)
			{
				SplineAdvencementThisTick += PlayerSettings->MovementParameters.ForwardSpeed * CurrentSpeedMod * OutOfBoundsSpeedMod;
			}
			else if (InputDirection.Y < 0)
			{
				SplineAdvencementThisTick -= PlayerSettings->MovementParameters.BackwardSpeed * CurrentSpeedMod * OutOfBoundsSpeedMod;
			}

			SplineAdvencementThisTick *= DeltaTime;

			//Handle case where distance goes beyond the current spline lengh, so it changes to the next spline according to the input direction
			while (CurrentRailSpline && (currentDistance + SplineAdvencementThisTick) > CurrentRailSpline->GetSplineLength())
			{
				SplineAdvencementThisTick = currentDistance + SplineAdvencementThisTick - CurrentRailSpline->GetSplineLength();
				currentDistance = 0;

				SetupRailPoints(CurrentRailEndPoint, ChoosenDirection);
			}

			if (CurrentRailSpline)
			{
				newTransform = CurrentRailSpline->GetTransformAtDistanceAlongSpline(currentDistance + SplineAdvencementThisTick, ESplineCoordinateSpace::World);
			}

			//TODO: Current game zone is not adapted with the direction

			PlayerSettings->MovementParameters.BoundMin;
			PlayerSettings->MovementParameters.BoundMax;
			FVector Location = newTransform.GetLocation();
			Location += PosOffset;
			newTransform.SetLocation(Location);
			this->SetActorTransform(newTransform);
		}

		break;
	}

	InputDirection = { 0,0 };
}

void APlayerPawn::SetupRailPoints(FRailModulePoint* RailPoint, ERailNodeConnection Direction)
{
	if (!RailPoint) 
	{
		Die();
		return;
	}

	CurrentRailStartPoint = RailPoint;
	CurrentRailSpline = nullptr;
	CurrentRailEndPoint = nullptr;
	CurrentDirection = ERailNodeConnection::None;
	
	TMap<ERailNodeConnection, TObjectPtr<USplineComponent>> splines = RailPoint->Splines;
	TMap<ERailNodeConnection, FRailModulePoint*> points = RailPoint->Points;
	
	int i = 0;
	
	switch (Direction)
	{
	case ERailNodeConnection::Left:
		while (i < LeftPriority.Num())
		{
			if (points.Contains(LeftPriority[i]) && splines.Contains(LeftPriority[i]))
			{
				CurrentRailSpline = splines[LeftPriority[i]];
				CurrentRailEndPoint = points[LeftPriority[i]];
				CurrentDirection = LeftPriority[i];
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
				CurrentRailEndPoint = points[RightPriority[i]];
				CurrentDirection = RightPriority[i];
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
				CurrentRailEndPoint = points[MiddlePriority[i]];
				CurrentDirection = MiddlePriority[i];
				i = MiddlePriority.Num();
			}
			i++;
		}

		break;
	}
	
	if (PlayerState == EPlayerState::Respawning)
	{
		TArray<ERailNodeConnection> AllowedConnectionsForRespawn {
			ERailNodeConnection::Front, ERailNodeConnection::Left, ERailNodeConnection::Right
		};
		
		if (!AllowedConnectionsForRespawn.Contains(CurrentDirection))
		{
			CurrentRailStartPoint = RailPoint;
			CurrentRailEndPoint = CurrentRailStartPoint->NextPoint;
			CurrentRailSpline = nullptr;
			return;
		}
	}
	
	if (!CurrentRailSpline)
	{
		Die();
		return;
	}
	
	if (!CachedRailSubsystem)
	{
		CachedRailSubsystem = GetWorld()->GetSubsystem<URailSectionSubsystem>();
	}
	if (CachedRailSubsystem)
	{
		CachedRailSubsystem->PlayerReachedNewPoint(PlayerId, *CurrentRailStartPoint);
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

void APlayerPawn::BehaviorOnHit_Implementation(int32 PlayerLobbyId, bool& GiveScore, float& ScoreToGive)
{
	GiveScore = false;
	ScoreToGive = 0;
	if (!bIsIntangible)
	{
		PC->PlayerScore -= GetScore_Implementation();
		if (PC->PlayerScore<0)
		{
			PC->PlayerScore = 0;
		}
		if (ResetTimerHandle.IsValid())
		{
			ResetTimerHandle.Invalidate();
		}
		PC->HUDShootRail->HUDPlayer->UpdateScoreText(PC->PlayerScore);
		bIsIntangible = true;
		PC->bCanShoot = false;
		PC->PlayerMaterial->SetScalarParameterValue("Opacity", 0.25);
		PC->HUDShootRail->CrossHair->SetCursorAlpha(0.25);
		GetWorldTimerManager().SetTimer(ResetTimerHandle, this, &APlayerPawn::TimerIntangible, PC->IntangibleTimer, false);
		
		CHECK_PTR(EffectSubsystem)
	
		EffectSubsystem->TriggerEffect(EEffects::PlayerGotHit, GetActorLocation(), 
		FRotator::ZeroRotator, PlayerId);
		EffectSubsystem->TriggerEffect(EEffects::PlayerHitPlayer, GetActorLocation(), 
		FRotator::ZeroRotator, PlayerLobbyId);
	}
}

void APlayerPawn::TimerIntangible()
{	
	bIsIntangible = false;
	PC->PlayerMaterial->SetScalarParameterValue("Opacity", 1);
	PC->HUDShootRail->CrossHair->SetCursorAlpha(1);
	PC->bCanShoot = true;
}

void APlayerPawn::RailHit()
{
	PlayerState = EPlayerState::Normal;
	
	FVector Dir = FVector::ForwardVector;
	
	// used as a while loop secured 
	for (int i = 0; i < 10; ++i)
	{
		FVector PointPos = CurrentRailStartPoint->NextPoint->PointPosition;
		FVector PointWorld = CurrentRailStartPoint->NextPoint->SectionOwner->GetActorTransform().TransformPosition(PointPos);
		PointWorld -= Dir * PlayerSettings->MovementParameters.JumpDistanceError;
		FVector DirToPlayer = (PointWorld - GetActorLocation()).GetSafeNormal();
		float DotResult = FVector::DotProduct(Dir, DirToPlayer);
		
		if (DotResult > 0)
		{
			break;
		}
		
		CurrentRailStartPoint = CurrentRailStartPoint->NextPoint;
	}
	
	if (!CurrentRailStartPoint)
	{
		return;
	}
	
	TArray<ERailNodeConnection> PointConnection = CurrentRailStartPoint->GetConnectionsAsArray({
		ERailNodeConnection::Front,
		ERailNodeConnection::HalfForward,
		ERailNodeConnection::SmallForward,
		ERailNodeConnection::Left,
		ERailNodeConnection::Right
	}, true);
	
	if (PointConnection.Num() > 0)
	{
		SetupRailPoints(CurrentRailStartPoint, PointConnection[0]);
		
		CHECK_PTR(EffectSubsystem)
	
		EffectSubsystem->TriggerEffect(EEffects::JumpEnd, GetActorLocation(), 
		FRotator::ZeroRotator, PlayerId);
	}
}

void APlayerPawn::HandleJump(float DeltaTime)
{
	FVector CurrentLocation = GetActorLocation();
	
	CurrentJumpTimer += DeltaTime;
	float Weight = CurrentJumpTimer / PlayerSettings->MovementParameters.JumpDuration;
	float HeightOffset = PlayerSettings->MovementParameters.JumpCurve->GetFloatValue(Weight);
	float Height = StartHeight + HeightOffset * PlayerSettings->MovementParameters.MaxJumpHeight;
	
	FVector Dir = FVector::ForwardVector;
	float Speed = PlayerSettings->MovementParameters.PhaseSpeeds[0];
	FVector Vel = Dir * Speed;
	
	CurrentLocation += Vel * DeltaTime;
	CurrentLocation.Z = Height;
	
	SetActorLocation(CurrentLocation);
	
	//if (Height < StartHeight)
	if (Height < StartHeight - 25.0f)
	{
		Die();
	}
}

int32 APlayerPawn::GetPlayerId()
{
	return PlayerId;
}

bool APlayerPawn::CanSideJumpOnPoint(FRailModulePoint& Point, ERailNodeConnection Direction)
{
	TArray<ERailNodeConnection> AllowedJumpConnection {
		ERailNodeConnection::Front,
		ERailNodeConnection::HalfForward,
		ERailNodeConnection::SmallForward,
	};
	
	if (Direction == ERailNodeConnection::Left)
	{
		if (!Point.LeftPoint) return false;
		if (Point.DoesConnectionsInclude(ERailNodeConnection::WallLeft)) return false;
		if (Point.LeftPoint->DoesConnectionsInclude(ERailNodeConnection::WallRight)) return false;
		if (Point.GetConnectionsAsArray(AllowedJumpConnection, true).Num() == 0) return false;
		
		return true;
	}
	else
	{
		if (!Point.RightPoint) return false;
		if (Point.DoesConnectionsInclude(ERailNodeConnection::WallRight)) return false;
		if (Point.RightPoint->DoesConnectionsInclude(ERailNodeConnection::WallLeft)) return false;
		if (Point.GetConnectionsAsArray(AllowedJumpConnection, true).Num() == 0) return false;
		
		return true;
	}
}