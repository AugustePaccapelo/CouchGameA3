// Fill out your copyright notice in the Description page of Project Settings.


#include "GameFramework/PlayerPawn.h"

#include "Components/SplineComponent.h"
#include "CouchGameA3/UI/Crosshair.h"
#include "Kismet/KismetMathLibrary.h"
#include "..\Rails/RailSectionSubsystem.h"
#include "Backend/CouchUtilities.h"
#include "Backend/Subsystem/EffectSubsystem.h"
#include "Backend/LobbySubsystem.h"
#include "Components/SplineMeshComponent.h"

// ----- Built-in ----- \\

APlayerPawn::APlayerPawn()
{
	PrimaryActorTick.bCanEverTick = true;
}

void APlayerPawn::BeginPlay()
{
	Super::BeginPlay();

	GetSubsystems();
	SetBaseVariables();

	CHECK_PTR_UOBJECT(RailSubsystem)
	CHECK_PTR_UOBJECT(RailSubsystem->FirstSection)
	TArray<FRailModulePoint*> FirstPoints = RailSubsystem->FirstSection->GetModulePoints(0);
	
	if (FirstPoints.IsValidIndex(PlayerId))
	{
		SetupRailPoints(FirstPoints[PlayerId], ERailNodeConnection::Front);
	}
	else
	{
		SetupRailPoints(FirstPoints[0], ERailNodeConnection::Front);
		COUCH_LOG_ERROR("First point index not valid.", SHOW_PAWN_ERRORS)
	}

	CurrentGamePhase = 0;
	SetPhaseSpeed(CurrentGamePhase);
	CurrentSpeed = CurrentPhaseSpeed;
	
	CHECK_PTR(CurrentRailStartPoint)
	CHECK_PTR_UOBJECT(CurrentRailStartPoint->SectionOwner)
	SetActorLocation(CurrentRailStartPoint->SectionOwner->GetActorLocation() + CurrentRailStartPoint->PointPosition);
	
	SetInvincibility(false);
}

void APlayerPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	switch (CurrentPlayerState)
	{
	case EPlayerState::Dead:
		//this->SetActorLocation(Camera->GetActorLocation());

		HandleDead(DeltaTime);
		
		/*
		if (!GetWorldTimerManager().IsTimerActive(RespawnTimerHandle))
		{
			GetWorldTimerManager().SetTimer(RespawnTimerHandle, this, &APlayerPawn::RespawnPlayer,
			                                PlayerSettings->RespawnDelay);
		}
		*/
		
		break;
	case EPlayerState::SideJumping:
		HandleSideJump(DeltaTime);
		break;
	case EPlayerState::NormalJumping:
		HandleJump(DeltaTime);
		break;
	case EPlayerState::Respawning:
		RespawnMovements(DeltaTime);
		break;
	case EPlayerState::Normal:
		//HandleNormal(DeltaTime);
		HandlePhysicNormalMovement(DeltaTime);
		break;
	default:
		break;
	}

	InputDirection = {0, 0};
	ThisTickCollisions.Empty();
}

// ----- Interfaces ----- \\
	
// ----- Start IShootable

float APlayerPawn::GetScore_Implementation()
{
	return dynamic_cast<APC_ShootRail*>(GetController())->ScoreToLoose;
}

void APlayerPawn::BehaviorOnHit_Implementation(int32 PlayerLobbyId, bool& GiveScore, float& ScoreToGive)
{
	GiveScore = false;
	ScoreToGive = 0;
	
	if (bIsIntangible)
	{
		return;
	}

	CHECK_PTR_UOBJECT(PC)
	
	PC->UpdateScore(PC->PlayerScore - GetScore_Implementation());
	
	if (ResetTimerHandle.IsValid())
	{
		ResetTimerHandle.Invalidate();
	}
	
	SetInvincibility(true, true);

	CHECK_PTR(EffectSubsystem)

	EffectSubsystem->TriggerEffect(EEffects::PlayerGotHit, GetActorLocation(), FVector(1),
	                               FRotator::ZeroRotator, PlayerId);
	EffectSubsystem->TriggerEffect(EEffects::PlayerHitPlayer, GetActorLocation(), FVector(1),
	                               FRotator::ZeroRotator, PlayerLobbyId);
}

// ----- End IShootable

// ----- Physics ----- \\

void APlayerPawn::HandlePhysicNormalMovement(float DeltaTime)
{
	if (!ComputeGameZone(DeltaTime))
	{
		ApplyBaseForces(DeltaTime);
	}
	
	// After respawning, we can be over the vide because of the floating movement
	//if (IsValid(CurrentRailSpline))
	if (!bIsFloating)
	{
		ApplySpeed(DeltaTime);
		CheckIfEndSpline();
	}
	else
	{
		FloatingMovement(DeltaTime);
	}
}

void APlayerPawn::SetPhaseSpeed(int32 Phase)
{
	CurrentGamePhase = FMath::Clamp(Phase, 0, PlayerSettings->MovementParameters.PhaseSpeeds.Num() - 1);
	CurrentPhaseSpeed = PlayerSettings->MovementParameters.PhaseSpeeds[CurrentGamePhase];
}

void APlayerPawn::ApplySpeed(float DeltaTime)
{
	CHECK_PTR_UOBJECT(CurrentRailSpline)

	FVector Direction = CurrentRailSpline->FindDirectionClosestToWorldLocation(
		GetActorLocation(), ESplineCoordinateSpace::World);
	FVector Position = GetActorLocation();
	Position += CurrentSpeed * Direction * DeltaTime;
	Position = CurrentRailSpline->FindLocationClosestToWorldLocation(Position, ESplineCoordinateSpace::World);
	Position += PosOffset;
	
	FRotator Rotation = CurrentRailSpline->FindRotationClosestToWorldLocation(Position, ESplineCoordinateSpace::World); 
	
	SetActorLocationAndRotation(Position, Rotation, true);
}

void APlayerPawn::CheckIfEndSpline()
{
	CHECK_PTR_UOBJECT(CurrentRailSpline)

	float CurrentSplineDistance = CurrentRailSpline->GetDistanceAlongSplineAtLocation(
		GetActorLocation(), ESplineCoordinateSpace::World);
	if (CurrentSplineDistance >= CurrentRailSpline->GetSplineLength() - DISTANCE_SPLINE_ERROR)
	{
		SetupRailPoints(CurrentRailEndPoint, ChoosenDirection);
		
		if (CurrentRailSpline)
		{
			const FVector Position = CurrentRailSpline->GetLocationAtDistanceAlongSpline(0.0f, ESplineCoordinateSpace::World);
			const FRotator Rotation = CurrentRailSpline->GetRotationAtDistanceAlongSpline(0.0f, ESplineCoordinateSpace::World);

			SetActorLocationAndRotation(Position + PosOffset, Rotation, true);
		}
	}
}

void APlayerPawn::ApplyBaseForces(float DeltaTime)
{
	if (InputDirection.Y == 0)
	{
		ApplyDampening(DeltaTime);
	}
	else if (InputDirection.Y > 0)
	{
		ApplyAcceleration(DeltaTime);
	}
	else
	{
		ApplyDeceleration(DeltaTime);
	}
}

void APlayerPawn::ApplyDampening(float DeltaTime)
{
	if (FMath::IsNearlyEqual(CurrentSpeed, CurrentPhaseSpeed, UE_KINDA_SMALL_NUMBER))
	{
		return;
	}
	
	bool bWasGreater = CurrentSpeed > CurrentPhaseSpeed;

	CurrentSpeed += PlayerSettings->MovementParameters.Dampening * DeltaTime * (bWasGreater ? -1.0f : 1.0f);

	if (bWasGreater)
	{
		if (CurrentSpeed < CurrentPhaseSpeed)
		{
			CurrentSpeed = CurrentPhaseSpeed;
		}
	}
	else
	{
		if (CurrentSpeed > CurrentPhaseSpeed)
		{
			CurrentSpeed = CurrentPhaseSpeed;
		}
	}
}

void APlayerPawn::ApplyAcceleration(float DeltaTime)
{
	if (CurrentSpeed > CurrentPhaseSpeed * PlayerSettings->MovementParameters.ForwardSpeedMultiplicator)
	{
		return;
	}
	
	CurrentSpeed += PlayerSettings->MovementParameters.Acceleration * DeltaTime;
}

void APlayerPawn::ApplyDeceleration(float DeltaTime)
{
	if (CurrentSpeed < CurrentPhaseSpeed * PlayerSettings->MovementParameters.BackwardSpeedMultiplicator)
	{
		return;
	}
	
	CurrentSpeed -= PlayerSettings->MovementParameters.Deceleration * DeltaTime;
}

bool APlayerPawn::ComputeGameZone(float DeltaTime)
{
	if (IsTooFarBackward())
	{
		if (CurrentSpeed < CurrentPhaseSpeed * PlayerSettings->MovementParameters.OutOfGameZoneSpeedMultiplicator)
		{
			CurrentSpeed += PlayerSettings->MovementParameters.OutOfGameZoneAcceleration * DeltaTime;
		}
		return true;
	}
	
	if (IsTooFarForward())
	{
		if (CurrentSpeed > CurrentPhaseSpeed * (1 / PlayerSettings->MovementParameters.OutOfGameZoneSpeedMultiplicator))
		{
			CurrentSpeed -= PlayerSettings->MovementParameters.OutOfGameZoneDeceleration * DeltaTime;
		}
		return true;
	}
	
	return false;
}

bool APlayerPawn::IsTooFarForward()
{
	return Camera->GetActorLocation().X + PlayerSettings->MovementParameters.BoundMax < this->GetActorLocation().X;
}

bool APlayerPawn::IsTooFarBackward()
{
	return Camera->GetActorLocation().X + PlayerSettings->MovementParameters.BoundMin > this->GetActorLocation().X;
}

// ----- Handle collisions ----- \\

void APlayerPawn::OnCollisionWithPlayer(APlayerPawn* OtherPlayer)
{
	if (!CanCollideWithPlayer(OtherPlayer))
	{
		return;
	}
	
	CHECK_PTR_UOBJECT(OtherPlayer);
	
	if (CurrentPlayerState == EPlayerState::SideJumping || OtherPlayer->CurrentPlayerState == EPlayerState::SideJumping)
	{
		HandleSideJumpCollision(OtherPlayer);
		return;
	}
	
	float MySpeed = SpeedBeforeCollision = CurrentSpeed;
	float OtherSpeed = OtherPlayer->SpeedBeforeCollision = OtherPlayer->CurrentSpeed;
	float Differential = MySpeed - OtherSpeed;
	
	if (FMath::Abs(Differential) < PlayerSettings->MovementParameters.MinSpeedDifferential)
	{
		return;
	}
	
	CollidedWithPlayer(OtherPlayer);
	
	MySpeed -= Differential * PlayerSettings->MovementParameters.BounceCollisionCoefficient;
	OtherSpeed += Differential * PlayerSettings->MovementParameters.BounceCollisionCoefficient;
	
	CurrentSpeed = MySpeed;
	OtherPlayer->CurrentSpeed = OtherSpeed;
}

bool APlayerPawn::CanCollideWithPlayer(APlayerPawn* OtherPlayer)
{
	return !ThisTickCollisions.Contains(OtherPlayer);
}

void APlayerPawn::CollidedWithPlayer(APlayerPawn* OtherPlayer)
{
	CHECK_PTR_UOBJECT(OtherPlayer);
	
	if (CurrentPlayerState != EPlayerState::Normal && OtherPlayer->CurrentPlayerState != EPlayerState::Normal)
	{
		return;
	}
	
	ThisTickCollisions.Add(OtherPlayer);
	OtherPlayer->ThisTickCollisions.Add(this);
	
	HandleVerticalCollision(OtherPlayer);
}

void APlayerPawn::HandleVerticalCollision(APlayerPawn* OtherPlayer)
{
	if (CurrentInput.Y * OtherPlayer->CurrentInput.Y < 0)
	{
		OtherPlayer->Die();
		Die();
	}
	else
	{
		float MyRelativeSpeed = CurrentSpeed - CurrentPhaseSpeed;
		float OtherRelativeSpeed = OtherPlayer->CurrentSpeed - OtherPlayer->CurrentPhaseSpeed;
		
		const float PercentageToSteal = PlayerSettings->CollisionPercentageSteal / 100.0f;
		
		if (FMath::Abs(MyRelativeSpeed) > FMath::Abs(OtherRelativeSpeed))
		{
			float Amount = OtherPlayer->PC->PlayerScore * PercentageToSteal;
			PC->UpdateScore(PC->PlayerScore + Amount);
			OtherPlayer->PC->UpdateScore(OtherPlayer->PC->PlayerScore - Amount);
		}
		else
		{
			float Amount = PC->PlayerScore * PercentageToSteal;
			PC->UpdateScore(PC->PlayerScore - Amount);
			OtherPlayer->PC->UpdateScore(OtherPlayer->PC->PlayerScore + Amount);
		}
	}
}

void APlayerPawn::HandleSideJumpCollision(APlayerPawn* OtherPlayer)
{
	ThisTickCollisions.Add(OtherPlayer);
	OtherPlayer->ThisTickCollisions.Add(this);
	
	bool bKillMySelf = CurrentPlayerState == EPlayerState::SideJumping;
	bool bKillOther = OtherPlayer->CurrentPlayerState == EPlayerState::SideJumping;
	
	if (bKillMySelf)
	{
		OtherPlayer->Die();
	}
	if (bKillOther)
	{
		Die();
	}
}

// ----- Setup ----- \\

void APlayerPawn::GetSubsystems()
{
	CHECK_WORLD()
	RailSubsystem = GetWorld()->GetSubsystem<URailSectionSubsystem>();
	CHECK_PTR_UOBJECT(GetGameInstance())
	EffectSubsystem = GetGameInstance()->GetSubsystem<UEffectSubsystem>();
}

void APlayerPawn::SetBaseVariables()
{
	ChoosenDirection = ERailNodeConnection::Front;
	canJump = true;
	CurrentTimeOverModule = 0.0f;
	
	PC = dynamic_cast<APC_ShootRail*>(GetController());
	CHECK_PTR_UOBJECT(PC)
	
	ULocalPlayer* LocalPlayer = PC->GetLocalPlayer();
	CHECK_PTR_UOBJECT(LocalPlayer)

	ULobbySubsystem* LobbySubsystem = GetGameInstance()->GetSubsystem<ULobbySubsystem>();

	CHECK_PTR(LobbySubsystem)
	
	PlayerId = LobbySubsystem->GetPartyPlayerIndexFromLocalPlayer(LocalPlayer);

	if (PlayerId == INDEX_NONE)
	{
		COUCH_LOG_ERROR("Unable to find PartyPlayerIndex for PlayerPawn", true)
	}
}

// ----- Inputs ----- \\

void APlayerPawn::InputDirectionUpdate(float horizontalInput, float verticalInput)
{
	if (abs(horizontalInput) >= PlayerSettings->MovementParameters.MinInputSide) InputDirection.X = horizontalInput;
	else InputDirection.X = 0;

	if (InputDirection.X != 0)
	{
		CurrentInput.X = InputDirection.X > 0 ? 1.0f : -1.0f;
	}
	else
	{
		CurrentInput.X = 0;
	}
	
	if (InputDirection.X > PlayerSettings->MovementParameters.MinInputSide) ChoosenDirection =
		ERailNodeConnection::Right;
	else if (InputDirection.X < -PlayerSettings->MovementParameters.MinInputSide) ChoosenDirection =
		ERailNodeConnection::Left;
	else ChoosenDirection = ERailNodeConnection::Front;

	if (abs(verticalInput) >= PlayerSettings->MovementParameters.MinInputUpDown) InputDirection.Y = verticalInput;
	else InputDirection.Y = 0;
	
	if (InputDirection.Y != 0)
	{
		CurrentInput.Y = InputDirection.Y > 0 ? 1.0f : -1.0f;
	}
	else
	{
		CurrentInput.Y = 0;
	}
}

float APlayerPawn::JumpInput()
{
	if (CurrentDirection != ERailNodeConnection::Front && CurrentDirection != ERailNodeConnection::HalfForward
		&& CurrentDirection != ERailNodeConnection::SmallForward)
	{
		return -PlayerSettings->MovementParameters.JumpCoolDown;
	}

	float thisJumpDuration = 0;

	if (canJump && (CurrentPlayerState == EPlayerState::Normal || CurrentPlayerState == EPlayerState::Respawning))
	{
		switch (ChoosenDirection)
		{
		case ERailNodeConnection::Left:
		case ERailNodeConnection::Right:
			if (CanSideJump(ChoosenDirection, false)) thisJumpDuration = PlayerSettings->MovementParameters.
				SideJumpDuration;
			break;
		default:
			if (CanForwardJump()) thisJumpDuration = PlayerSettings->MovementParameters.JumpDuration;
			break;
		}

		thisJumpDuration += PlayerSettings->MovementParameters.JumpCoolDown;
	}

	return thisJumpDuration;
}

// ----- States ----- \\

// ----- Tick

void APlayerPawn::HandleNormal(float DeltaTime)
{
	CHECK_PTR(CurrentRailStartPoint)
	CHECK_PTR(CurrentRailSpline)

	float OutOfBoundsSpeedMod = ComputeSpeedBoundsMultiplier();

	float CurrentSpeedMod = 1;

	FTransform newTransform;

	float currentDistance = CurrentRailSpline->GetDistanceAlongSplineAtLocation(
		this->GetActorLocation(), ESplineCoordinateSpace::World);

	SplineAdvencementThisTick += PlayerSettings->MovementParameters.PhaseSpeeds[UKismetMathLibrary::Min(
		CurrentGamePhase, PlayerSettings->MovementParameters.PhaseSpeeds.Num())];

	if (InputDirection.Y > 0)
	{
		SplineAdvencementThisTick += PlayerSettings->MovementParameters.ForwardSpeed * CurrentSpeedMod *
			OutOfBoundsSpeedMod;
	}
	else if (InputDirection.Y < 0)
	{
		SplineAdvencementThisTick -= PlayerSettings->MovementParameters.BackwardSpeed * CurrentSpeedMod *
			OutOfBoundsSpeedMod;
	}

	SplineAdvencementThisTick *= DeltaTime;

	while (CurrentRailSpline && (currentDistance + SplineAdvencementThisTick) > CurrentRailSpline->GetSplineLength())
	{
		SplineAdvencementThisTick = currentDistance + SplineAdvencementThisTick - CurrentRailSpline->GetSplineLength();
		currentDistance = 0;

		SetupRailPoints(CurrentRailEndPoint, ChoosenDirection);
	}

	if (CurrentRailSpline)
	{
		newTransform = CurrentRailSpline->GetTransformAtDistanceAlongSpline(
			currentDistance + SplineAdvencementThisTick, ESplineCoordinateSpace::World);
	}

	FVector Location = newTransform.GetLocation();
	Location += PosOffset;
	newTransform.SetLocation(Location);
	this->SetActorTransform(newTransform);
}

void APlayerPawn::HandleJump(float DeltaTime)
{
	FVector CurrentLocation = GetActorLocation();

	CurrentJumpTimer += DeltaTime;
	float Weight = CurrentJumpTimer / PlayerSettings->MovementParameters.JumpDuration;
	float HeightOffset = PlayerSettings->MovementParameters.JumpCurve->GetFloatValue(Weight);
	float Height = StartHeight + HeightOffset * PlayerSettings->MovementParameters.MaxJumpHeight;

	FVector Dir = FVector::ForwardVector;
	FVector Vel = Dir * CurrentPhaseSpeed;

	CurrentLocation += Vel * DeltaTime;
	CurrentLocation.Z = Height;

	SetActorLocation(CurrentLocation, true);

	//if (Height < StartHeight)
	if (Height < StartHeight - 25.0f)
	{
		Die();
		CHECK_PTR(CurrentRailStartPoint);
		CHECK_PTR(CurrentRailStartPoint->NextPoint);
		SetupRailPoints(CurrentRailStartPoint->NextPoint, ChoosenDirection);
	}
}

void APlayerPawn::HandleSideJump(float DeltaTime)
{
	CHECK_PTR(CurrentRailStartPoint);
	CHECK_PTR(CurrentRailStartPoint->SectionOwner);
	CHECK_PTR(SideJumpTarget);
	CHECK_PTR(SideJumpTarget->SectionOwner);
	
	FVector CurrentLocation = GetActorLocation();

	CurrentJumpTimer += DeltaTime;
	float Weight = CurrentJumpTimer / PlayerSettings->MovementParameters.JumpDuration;
	float HeightOffset = PlayerSettings->MovementParameters.JumpCurve->GetFloatValue(Weight);
	float Height = StartHeight + HeightOffset * PlayerSettings->MovementParameters.MaxJumpHeight;

	FVector Dir = FVector::ForwardVector;
	FVector Vel = Dir * CurrentPhaseSpeed;

	CurrentLocation += Vel * DeltaTime;
	CurrentLocation.Z = Height;

	float YStart = CurrentRailStartPoint->PointPosition.Y + CurrentRailStartPoint->SectionOwner->GetActorLocation().Y;
	float YEnd = SideJumpTarget->PointPosition.Y + SideJumpTarget->SectionOwner->GetActorLocation().Y;
	CurrentLocation.Y = FMath::Lerp(YStart, YEnd, Weight);
	
	SetActorLocation(CurrentLocation, true);

	//if (Height < StartHeight)
	if (Height < StartHeight - 25.0f)
	{
		Die();
		CHECK_PTR(CurrentRailStartPoint);
		CHECK_PTR(CurrentRailStartPoint->NextPoint);
		SetupRailPoints(CurrentRailStartPoint->NextPoint, ChoosenDirection);
	}
	
	/*
	SideJumpAlpha += DeltaTime / PlayerSettings->MovementParameters.SideJumpDuration;
	SideJumpAlpha = FMath::Clamp(SideJumpAlpha, 0, 1);
	FVector newLocation = FMath::Lerp(SideJumpStart, SideJumpEnd, SideJumpAlpha);

	this->SetActorLocation(newLocation);

	if (SideJumpAlpha >= 1)
	{
		CurrentPlayerState = EPlayerState::Normal;
	}
	*/
}

void APlayerPawn::FloatingMovement(float DeltaTime)
{
	bIsFloating = true;
	
	CHECK_PTR(CurrentRailStartPoint);
	CHECK_PTR(CurrentRailStartPoint->SectionOwner);
	CHECK_PTR(CurrentRailStartPoint->NextPoint);
	CHECK_PTR(CurrentRailStartPoint->NextPoint->SectionOwner);
	
	FVector StartWorldPos = CurrentRailStartPoint->PointPosition + CurrentRailStartPoint->SectionOwner->GetActorLocation();
	FVector EndWorldPos = CurrentRailStartPoint->NextPoint->PointPosition + CurrentRailStartPoint->NextPoint->SectionOwner->GetActorLocation();
	
	FVector StartToEnd = EndWorldPos - StartWorldPos;
	FVector DirStartToEnd = StartToEnd.GetSafeNormal();
	float ModuleLength = StartToEnd.Length();
	
	CurrentTimeOverModule += DeltaTime;
	float TargetTime = ModuleLength / CurrentPhaseSpeed;
	float LerpWeight = FMath::Clamp(CurrentTimeOverModule / TargetTime, 0.0f, 1.0f);
	
	FVector WorldLocation = FMath::Lerp(StartWorldPos, EndWorldPos, LerpWeight);
	WorldLocation += PosOffset;
	FRotator Rotation = DirStartToEnd.Rotation();
	
	SetActorLocationAndRotation(WorldLocation, Rotation, true);
	
	if (FMath::IsNearlyEqual(LerpWeight, 1.0f, UE_KINDA_SMALL_NUMBER))
	{
		CurrentTimeOverModule = 0.0f;
		SetupRailPoints(CurrentRailStartPoint->NextPoint, ChoosenDirection);
	}
}

void APlayerPawn::HandleDead(float DeltaTime)
{
	FloatingMovement(DeltaTime);
}

// ----- Base Movements

void APlayerPawn::SetupRailPoints(FRailModulePoint* RailPoint, ERailNodeConnection Direction)
{
	if (!RailPoint)
	{
		Die();
		return;
	}

	CurrentRailStartPoint = RailPoint;
	CurrentRailEndPoint = nullptr;
	CurrentRailSpline = nullptr;
	CurrentDirection = ERailNodeConnection::None;

	if (CurrentRailStartPoint->DoesConnectionsInclude(Direction))
	{
		CurrentRailEndPoint = CurrentRailStartPoint->Points[Direction];
		CurrentRailSpline = CurrentRailStartPoint->Splines[Direction];
		CurrentDirection = Direction;
	}
	else
	{
		for (ERailNodeConnection ConnectionToTest : Priorities)
		{
			if (!CurrentRailStartPoint->DoesConnectionsInclude(ConnectionToTest))
			{
				continue;
			}
			
			CurrentRailEndPoint = CurrentRailStartPoint->Points[ConnectionToTest];
			CurrentRailSpline = CurrentRailStartPoint->Splines[ConnectionToTest];
			CurrentDirection = ConnectionToTest;
			break;
		}
	}

	if (CurrentPlayerState == EPlayerState::Respawning || CurrentPlayerState == EPlayerState::Dead)
	{
		TArray<ERailNodeConnection> AllowedConnectionsForRespawn{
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

	if (CurrentPlayerState == EPlayerState::Normal && CurrentRailSpline)
	{
		bIsFloating = false;
	}
	
	if (!RailSubsystem)
	{
		RailSubsystem = GetWorld()->GetSubsystem<URailSectionSubsystem>();
	}
	if (RailSubsystem)
	{
		RailSubsystem->PlayerReachedNewPoint(PlayerId, *CurrentRailStartPoint, this);
	}
}

float APlayerPawn::ComputeSpeedBoundsMultiplier()
{
	float OutOfBoundsSpeedMod = 1;
		
	if (Camera->GetActorLocation().X + PlayerSettings->MovementParameters.BoundMin > this->GetActorLocation().X)
	{
		InputDirection.Y = 1;
		float x = ((Camera->GetActorLocation().X + PlayerSettings->MovementParameters.BoundMin) - this->
			GetActorLocation().X) / 100.0f;
		x = FMath::Min(x, 0);
		OutOfBoundsSpeedMod += log(1 + x) * log(1 + x) * x;
	}
	if (Camera->GetActorLocation().X + PlayerSettings->MovementParameters.BoundMax < this->GetActorLocation().X)
	{
		InputDirection.Y = -1;
		float x = (this->GetActorLocation().X - (Camera->GetActorLocation().X + PlayerSettings->MovementParameters.
			BoundMax)) / 100.0f;
		x = FMath::Min(x, 0);
		OutOfBoundsSpeedMod += log(1 + x) * log(1 + x) * x;
	}

	return OutOfBoundsSpeedMod;
}

// ----- Jump

bool APlayerPawn::CanForwardJump()
{
	if (CurrentDirection != ERailNodeConnection::Front && CurrentDirection != ERailNodeConnection::HalfForward
		&& CurrentDirection != ERailNodeConnection::SmallForward)
	{
		return false;
	}

	StartHeight = GetActorLocation().Z;
	CurrentJumpTimer = 0;
	CurrentPlayerState = EPlayerState::NormalJumping;

	CHECK_PTR(EffectSubsystem, true)

	EffectSubsystem->TriggerEffect(EEffects::JumpStart, GetActorLocation() + FootsPositionOffset, FVector(1),
	                               FRotator::ZeroRotator, PlayerId);

	return true;
}

bool APlayerPawn::CanSideJump(ERailNodeConnection jumpDirection, bool forcedMovement)
{
	if (CurrentPlayerState != EPlayerState::Normal && CurrentPlayerState != EPlayerState::Respawning) return false;
	
	bool bJump = CanSideJumpOnPoint(*CurrentRailStartPoint, jumpDirection, SideJumpTarget);
	
	if (bJump)
	{
		StartHeight = GetActorLocation().Z;
		CurrentJumpTimer = 0;
		CurrentPlayerState = EPlayerState::SideJumping;
		
		CHECK_PTR(EffectSubsystem, true)

		EffectSubsystem->TriggerEffect(EEffects::JumpStart, GetActorLocation() + FootsPositionOffset, 
			FVector(1), FRotator::ZeroRotator, PlayerId);
	}
	
	return bJump;
	
	/*
	if (jumpDirection == ERailNodeConnection::Left)
	{
		if (CanSideJumpOnPoint(*CurrentRailStartPoint, ERailNodeConnection::Left, SideJumpTarget))
			CurrentPlayerState = EPlayerState::SideJumping;
	}
	else
	{
		if (CanSideJumpOnPoint(*CurrentRailStartPoint, ERailNodeConnection::Right, SideJumpTarget))
		{
			CurrentPlayerState = EPlayerState::SideJumping;
		}
	}
	return false;
	*/
	
	/*
	switch (jumpDirection)
	{
	case ERailNodeConnection::Left:
		if (CanSideJumpOnPoint(*CurrentRailStartPoint, ERailNodeConnection::Left))
		{
			CurrentPlayerState = EPlayerState::SideJumping;

			if (!CurrentRailStartPoint->DoesConnectionsInclude(CurrentDirection))
			{
				return false;
			}

			CHECK_PTR_UOBJECT(CurrentRailStartPoint->Splines[CurrentDirection], false)

			SideJumpStart = this->GetActorLocation();
			SideJumpEnd = CurrentRailStartPoint->LeftPoint->Splines[ERailNodeConnection::Front]->
				FindLocationClosestToWorldLocation(SideJumpStart, ESplineCoordinateSpace::World);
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
			CurrentPlayerState = EPlayerState::SideJumping;

			if (!CurrentRailStartPoint->DoesConnectionsInclude(CurrentDirection))
			{
				return false;
			}

			CHECK_PTR_UOBJECT(CurrentRailStartPoint->Splines[CurrentDirection], false)

			SideJumpStart = CurrentRailStartPoint->Splines[CurrentDirection]->FindLocationClosestToWorldLocation(
				this->GetActorLocation(), ESplineCoordinateSpace::World);
			SideJumpEnd = CurrentRailStartPoint->RightPoint->Splines[ERailNodeConnection::Front]->
				FindLocationClosestToWorldLocation(SideJumpStart, ESplineCoordinateSpace::World);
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
	*/
}

bool APlayerPawn::CanSideJumpOnPoint(FRailModulePoint& Point, ERailNodeConnection Direction, FRailModulePoint*& TargetPoint)
{
	TargetPoint = nullptr;

	FRailModulePoint* CandidatePoint = nullptr;
	ERailNodeConnection WallDirection;
	
	if (Direction == ERailNodeConnection::Left)
	{
		CandidatePoint = Point.LeftPoint;
		WallDirection = ERailNodeConnection::WallRight;

		if (Point.DoesConnectionsInclude(ERailNodeConnection::WallLeft))
			return false;
	}
	else if (Direction == ERailNodeConnection::Right)
	{
		CandidatePoint = Point.RightPoint;
		WallDirection = ERailNodeConnection::WallLeft;

		if (Point.DoesConnectionsInclude(ERailNodeConnection::WallRight))
			return false;
	}
	else
	{
		return false;
	}

	if (!CandidatePoint)
	{
		return false;
	}

	if (CandidatePoint->DoesConnectionsInclude(WallDirection))
	{
		return false;
	}

	TArray<ERailNodeConnection> AllowedConnections{
		ERailNodeConnection::Front
	};

	if (CandidatePoint->GetConnectionsAsArray(AllowedConnections, true).Num() == 0)
	{
		return false;
	}
	
	TargetPoint = CandidatePoint;
	return true;
}

// ----- Respawn

void APlayerPawn::RespawnPlayer()
{
	GetWorldTimerManager().ClearTimer(RespawnTimerHandle);

	SetActorEnableCollision(true);
	SetActorHiddenInGame(false);
	
	//FindRespawnPoint();

	//SetupRailPoints(RespawnTargetRailPoint, ERailNodeConnection::Front);

	CurrentPlayerState = EPlayerState::Respawning;

	if (ResetTimerHandle.IsValid())
	{
		ResetTimerHandle.Invalidate();
	}

	GetWorldTimerManager().SetTimer(FinishRespawnTimerHandle, this, &APlayerPawn::FinishRespawn, PC->IntangibleTimer,
	                                false);
}

void APlayerPawn::FindRespawnPoint()
{
	RespawnTargetRailPoint = CurrentRailStartPoint;

	for (int i = 1; i < PlayerSettings->ModulesUntilRespawn; i++)
	{
		if (RespawnTargetRailPoint && RespawnTargetRailPoint->NextPoint) RespawnTargetRailPoint = RespawnTargetRailPoint
			->NextPoint;
		else
		{
			RespawnTargetRailPoint = nullptr;
		}
	}

	bool canConnect = false;
	int i = 0;
	do
	{
		if (RespawnTargetRailPoint && RespawnTargetRailPoint->NextPoint) RespawnTargetRailPoint = RespawnTargetRailPoint
			->NextPoint;
		else
		{
			RespawnTargetRailPoint = nullptr;
		}

		if (!RespawnTargetRailPoint)
		{
			UE_LOG(LogTemp, Warning, TEXT("Respawn failed, giving up for player %d"), PlayerId);
			break;
		}

		TArray<ERailNodeConnection> NeededConnections = {
			ERailNodeConnection::Front, ERailNodeConnection::Left, ERailNodeConnection::Right
		};
		TArray<ERailNodeConnection> Connections = RespawnTargetRailPoint->
			GetConnectionsAsArray(NeededConnections, true);

		if (Connections.Num() > 0)
		{
			for (ERailNodeConnection Connection : Connections)
			{
				if (RespawnTargetRailPoint->Points[Connection]->GetConnectionsAsArray(NeededConnections, true).Num() >
					0) canConnect = true;
			}
		}

		i++;
		if (i >= 100)
		{
			UE_LOG(LogTemp, Warning, TEXT("Too many iteration."))
			break;
		}
	}
	while (!canConnect);
}

void APlayerPawn::RespawnMovements(float DeltaTime)
{
	FloatingMovement(DeltaTime);
	
	/*
	CHECK_PTR(CurrentRailStartPoint);

	float OutOfBoundsSpeedMod = ComputeSpeedBoundsMultiplier();

	FTransform newTransform;

	SplineAdvencementThisTick += PlayerSettings->MovementParameters.PhaseSpeeds[UKismetMathLibrary::Min(
		CurrentGamePhase, PlayerSettings->MovementParameters.PhaseSpeeds.Num())];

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
		float currentDistance = CurrentRailSpline->GetDistanceAlongSplineAtLocation(
			this->GetActorLocation(), ESplineCoordinateSpace::World);

		while (CurrentRailSpline && (currentDistance + SplineAdvencementThisTick) > CurrentRailSpline->
			GetSplineLength())
		{
			SplineAdvencementThisTick = currentDistance + SplineAdvencementThisTick - CurrentRailSpline->
				GetSplineLength();
			currentDistance = 0;

			SetupRailPoints(CurrentRailEndPoint, ERailNodeConnection::Front);
		}

		if (CurrentRailSpline)
		{
			newTransform = CurrentRailSpline->GetTransformAtDistanceAlongSpline(
				currentDistance + SplineAdvencementThisTick, ESplineCoordinateSpace::World);
		}
	}
	else
	{
		CHECK_PTR(CurrentRailStartPoint);
		CHECK_PTR(CurrentRailEndPoint);

		FVector NewPos = newTransform.GetLocation();
		FVector StartToEndPoint = CurrentRailEndPoint->PointPosition - CurrentRailStartPoint->PointPosition;
		FVector Dir = StartToEndPoint.GetSafeNormal();
		NewPos += Dir * SplineAdvencementThisTick;
		newTransform.SetLocation(NewPos);

		FVector PlayerToStartPoint = CurrentRailStartPoint->PointPosition - GetActorLocation();
		if (PlayerToStartPoint.SquaredLength() >= StartToEndPoint.SquaredLength())
		{
			SetupRailPoints(CurrentRailEndPoint, ERailNodeConnection::Front);
		}
	}

	PlayerSettings->MovementParameters.BoundMin;
	PlayerSettings->MovementParameters.BoundMax;
	FVector Location = newTransform.GetLocation();
	Location += PosOffset;
	newTransform.SetLocation(Location);
	this->SetActorTransform(newTransform);
	*/
}

void APlayerPawn::FinishRespawn()
{
	SetInvincibility(false);

	CurrentPlayerState = EPlayerState::Normal;

	//SetupRailPoints(CurrentRailStartPoint, ERailNodeConnection::Front);
}

// ----- Other

void APlayerPawn::Die()
{
	CHECK_PTR(CurrentRailStartPoint);
	CHECK_PTR(CurrentRailStartPoint->NextPoint);
	
	SetInvincibility(true);
	
	CurrentTimeOverModule = 0.0f;
	
	SetActorEnableCollision(false);
	SetActorHiddenInGame(true);

	CurrentPlayerState = EPlayerState::Dead;

	GetWorldTimerManager().SetTimer(RespawnTimerHandle, this, &APlayerPawn::RespawnPlayer, PlayerSettings->RespawnDelay);
	
	SetupRailPoints(CurrentRailStartPoint->NextPoint, ChoosenDirection);
	
	CHECK_PTR(EffectSubsystem)

	EffectSubsystem->TriggerEffect(EEffects::PlayerDie, GetActorLocation(), FVector(1),
	                               FRotator::ZeroRotator, PlayerId);
}

// ----- Others ----- \\

void APlayerPawn::TimerIntangible()
{
	SetInvincibility(false);
}

int32 APlayerPawn::GetPlayerId()
{
	return PlayerId;
}

void APlayerPawn::RailHit(USplineMeshComponent* SplineMesh)
{
	CHECK_PTR_UOBJECT(SplineMesh);
	CHECK_PTR_UOBJECT(RailSubsystem);
	
	USplineComponent* Spline = RailSubsystem->GetSplineFromSplineMesh(PlayerId, SplineMesh);
	CHECK_PTR_UOBJECT(Spline);
	
	FRailModulePoint* LandingRailModulePoint = RailSubsystem->GetSplineStartModulePoint(PlayerId, Spline);
	CHECK_PTR(LandingRailModulePoint);
	
	ERailNodeConnection Direction = LandingRailModulePoint->FindConnectionOfSpline(Spline);
	
	if (Direction == ERailNodeConnection::None)
	{
		return;
	}
	
	CurrentRailStartPoint = LandingRailModulePoint;
	CurrentRailEndPoint = LandingRailModulePoint->Points[Direction];
	CurrentRailSpline = Spline;
	CurrentDirection = Direction;
	
	CurrentPlayerState = EPlayerState::Normal;

	CHECK_PTR(EffectSubsystem)

	EffectSubsystem->TriggerEffect(EEffects::JumpEnd, GetActorLocation(), FVector(1), FRotator::ZeroRotator, PlayerId);
	
	/*
	FVector Dir = FVector::ForwardVector;

	CHECK_PTR(CurrentRailStartPoint)
	
	// used as a while loop secured 
	for (int i = 0; i < 10; ++i)
	{
		FVector PointPos = CurrentRailStartPoint->NextPoint->PointPosition;
		FVector PointWorld = CurrentRailStartPoint->NextPoint->SectionOwner->GetActorTransform().
		                                            TransformPosition(PointPos);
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

		EffectSubsystem->TriggerEffect(EEffects::JumpEnd, GetActorLocation(), FVector(1),
		                               FRotator::ZeroRotator, PlayerId);
	}
	*/
}

void APlayerPawn::SetInvincibility(bool bInvincible, bool bStartTimer)
{
	CHECK_PTR_UOBJECT(PC)
	CHECK_PTR_UOBJECT(PC->PlayerMaterial)
	CHECK_PTR_UOBJECT(PC->HUDShootRail)
	CHECK_PTR_UOBJECT(PC->HUDShootRail->CrossHair)
	
	float Opacity = bInvincible ? 0.25f : 1.0f;
	
	bIsIntangible = bInvincible;
	PC->PlayerMaterial->SetScalarParameterValue("Opacity", Opacity);
	PC->HUDShootRail->CrossHair->SetCursorAlpha(Opacity);
	PC->bCanShoot = !bInvincible;
	if (bStartTimer)
	{
		GetWorldTimerManager().SetTimer(ResetTimerHandle, this, &APlayerPawn::TimerIntangible, PC->IntangibleTimer, false);
	}
	
	OnInvicibilityChange.Broadcast(bInvincible);
}