// Fill out your copyright notice in the Description page of Project Settings.


#include "GameFramework/PlayerPawn.h"
#include "Components/SplineComponent.h"
#include "CouchGameA3/UI/Crosshair.h"
#include "..\Rails/RailSectionSubsystem.h"
#include "Backend/CouchUtilities.h"
#include "Backend/Subsystem/EffectSubsystem.h"
#include "Backend/LobbySubsystem.h"
#include "Components/SplineMeshComponent.h"

// ----- Events ----- \\

void APlayerPawn::CEOnJump_Implementation()
{
	
}

void APlayerPawn::CEOnSideJump_Implementation()
{
	
}

void APlayerPawn::CEOnLand_Implementation()
{
	
}

void APlayerPawn::CEOnStartAccelerate_Implementation()
{
	
}

void APlayerPawn::CEOnStopAccelerate_Implementation()
{
	
}

void APlayerPawn::CEOnStartDecelerate_Implementation()
{
	
}

void APlayerPawn::CEOnStopDecelerate_Implementation()
{
	
}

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
		HandleDead(DeltaTime);
		break;
	case EPlayerState::SideJumping:
		HandleSideJump(DeltaTime);
		break;
	case EPlayerState::NormalJumping:
		HandleJump(DeltaTime);
		break;
	case EPlayerState::Normal:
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

// ----- WaterLily ----- \\

float APlayerPawn::ComputeWaterLilyPitch(float DeltaTime, float CurrentPitch)
{
	// When accelerating
	if (bIsElevatingWaterLily)
	{
		// If pitch not reached
		if (CurrentPitch > WaterLilyMinPitch)
		{
			WaterLilyCurrentPitchSpeed += WaterLilyPitchAcceleration * DeltaTime * -1.0f;
		}
		// If reached, reset speed
		else
		{
			WaterLilyCurrentPitchSpeed = 0.0f;
		}
	}
	
	// When decelerating
	if (bIsLoweringWaterLily)
	{
		// If pitch not reached
		if (CurrentPitch < WaterLilyMaxPitch)
		{
			WaterLilyCurrentPitchSpeed += WaterLilyPitchAcceleration * DeltaTime;
		}
		// If reached, reset speed
		else
		{
			WaterLilyCurrentPitchSpeed = 0.0f;
		}
	}
	
	// If no inputs
	if (!bIsElevatingWaterLily && !bIsLoweringWaterLily)
	{
		// If almost target pitch lock it
		if (FMath::IsNearlyEqual(CurrentPitch, WaterLilyTargetPitch, WaterLilyPitchError))
		{
			CurrentPitch = WaterLilyTargetPitch;
			WaterLilyCurrentPitchSpeed = 0.0f;
		}
		// Else apply opposite velocity
		else
		{
			float SpeedDir = CurrentPitch > WaterLilyTargetPitch ? -1.0f : 1.0f;
			WaterLilyCurrentPitchSpeed += WaterLilyReturningSpeed * SpeedDir * DeltaTime;
		}
	}
	
	// Apply speed
	CurrentPitch += WaterLilyCurrentPitchSpeed * DeltaTime;
	CurrentPitch = FMath::Clamp(CurrentPitch, WaterLilyMinPitch, WaterLilyMaxPitch);
	
	return CurrentPitch;
}

// ----- Physics ----- \\

void APlayerPawn::HandlePhysicNormalMovement(float DeltaTime)
{
	if (bIsFloating)
	{
		FloatingMovement(DeltaTime);
		return;
	}
	
	if (!ComputeGameZone(DeltaTime))
	{
		ApplyBaseForces(DeltaTime);
		ApplySpeed(DeltaTime, CurrentSpeed);
	}
	else
	{
		ApplySpeed(DeltaTime, OutOfZoneSpeed);
		CurrentSpeed = CurrentPhaseSpeed;
	}
	
	CheckIfEndSpline();
}

void APlayerPawn::SetPhaseSpeed(int32 Phase)
{
	CurrentGamePhase = FMath::Clamp(Phase, 0, PlayerSettings->MovementParameters.PhaseSpeeds.Num() - 1);
	CurrentPhaseSpeed = PlayerSettings->MovementParameters.PhaseSpeeds[CurrentGamePhase];
}

void APlayerPawn::ApplySpeed(float DeltaTime, float Speed)
{
	if (!IsValid(CurrentRailSpline))
	{
		COUCH_LOG_WARNING("Tried to apply speed whitouth spline, calling die", SHOW_PAWN_DIES)
		Die();
		return;
	}
	//CHECK_PTR_UOBJECT(CurrentRailSpline)

	FVector Direction = CurrentRailSpline->FindDirectionClosestToWorldLocation(
		GetActorLocation(), ESplineCoordinateSpace::World);
	FVector Position = GetActorLocation();
	Position += Speed * Direction * DeltaTime;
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
	
	if (InputDirection.Y > 0)
	{
		ApplyAcceleration(DeltaTime);
	}
	else
	{
		if (bHasTriggeredAcceleration)
		{
			CEOnStopAccelerate();
		}
		
		bWasAccelerating = false;
		bHasTriggeredAcceleration = false;
	}
	
	if (InputDirection.Y < 0)
	{
		ApplyDeceleration(DeltaTime);
	}
	else
	{
		if (bHasTriggeredDeceleration)
		{
			CEOnStopDecelerate();
		}
		
		bWasDecelerating = false;
		bHasTriggeredDeceleration = false;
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
		bWasAccelerating = false;
		return;
	}
	
	CurrentSpeed += PlayerSettings->MovementParameters.Acceleration * DeltaTime;
	
	if (!bWasAccelerating)
	{
		bWasAccelerating = true;
		SpeedBeforeAcceleration = CurrentSpeed;
	}
	else
	{
		if (!bHasTriggeredAcceleration && CurrentSpeed - SpeedBeforeAcceleration >= PlayerSettings->MovementParameters.SpeedChangeToTriggerAcceleration)
		{
			bHasTriggeredAcceleration = true;
			
			CEOnStartAccelerate();
			
			CHECK_PTR_UOBJECT(EffectSubsystem)
			
			EffectSubsystem->TriggerEffect(EEffects::Accelerate, GetActorLocation(), FVector(1), 
				GetActorRotation(), PlayerId);
		}
	}
}

void APlayerPawn::ApplyDeceleration(float DeltaTime)
{
	if (CurrentSpeed < CurrentPhaseSpeed * PlayerSettings->MovementParameters.BackwardSpeedMultiplicator)
	{
		bWasDecelerating = false;
		return;
	}
	
	CurrentSpeed -= PlayerSettings->MovementParameters.Deceleration * DeltaTime;
	
	if (!bWasDecelerating)
	{
		bWasDecelerating = true;
		SpeedBeforeAcceleration = CurrentSpeed;
	}
	else
	{
		if (!bHasTriggeredDeceleration && SpeedBeforeAcceleration - CurrentSpeed >= PlayerSettings->MovementParameters.SpeedChangeToTriggerDeceleration)
		{
			bHasTriggeredDeceleration = true;
			
			CEOnStartDecelerate();
			
			CHECK_PTR_UOBJECT(EffectSubsystem)
			
			EffectSubsystem->TriggerEffect(EEffects::Decelerate, GetActorLocation(), FVector(1), 
				GetActorRotation(), PlayerId);
		}
	}
}

bool APlayerPawn::ComputeGameZone(float DeltaTime)
{
	if (IsTooFarBackward())
	{
		if (OutOfZoneSpeed < CurrentPhaseSpeed * PlayerSettings->GameZoneParameters.OutOfGameZoneSpeedMultiplicator)
		{
			OutOfZoneSpeed += PlayerSettings->GameZoneParameters.OutOfGameZoneAcceleration * DeltaTime;
		}
		return true;
	}
	
	if (IsTooFarForward())
	{
		if (OutOfZoneSpeed > CurrentPhaseSpeed * (1 / PlayerSettings->GameZoneParameters.OutOfGameZoneSpeedMultiplicator))
		{
			OutOfZoneSpeed -= PlayerSettings->GameZoneParameters.OutOfGameZoneDeceleration * DeltaTime;
		}
		return true;
	}
	
	OutOfZoneSpeed = CurrentPhaseSpeed;
	return false;
}

bool APlayerPawn::IsTooFarForward()
{
	return Camera->GetActorLocation().X + PlayerSettings->GameZoneParameters.BoundMax < this->GetActorLocation().X;
}

bool APlayerPawn::IsTooFarBackward()
{
	return Camera->GetActorLocation().X + PlayerSettings->GameZoneParameters.BoundMin > this->GetActorLocation().X;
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
	
	float MinSpeedDiff = PlayerSettings->MovementParameters.MinSpeedDifferential;
	float MaxSpeedDiff = PlayerSettings->MovementParameters.MaxSpeedTransfer;
	float SpeedDiff = FMath::Clamp(Differential * PlayerSettings->MovementParameters.BounceCollisionCoefficient,
		MinSpeedDiff, MaxSpeedDiff);
	
	MySpeed -= SpeedDiff;
	OtherSpeed += SpeedDiff;
	
	CurrentSpeed = MySpeed;
	OtherPlayer->CurrentSpeed = OtherSpeed;
	
	TriggerCollisionEffect(OtherPlayer);
}

void APlayerPawn::TriggerCollisionEffect(APlayerPawn* OtherPlayer)
{
	CHECK_PTR_UOBJECT(EffectSubsystem)
	
	EffectSubsystem->TriggerEffect(EEffects::PlayerCollisionPrimary, FVector(0), FVector(1), 
		FRotator::ZeroRotator, PlayerId, RootComponent);
	EffectSubsystem->TriggerEffect(EEffects::PlayerCollisionSecondary, FVector(0), FVector(1), 
		FRotator::ZeroRotator, OtherPlayer->PlayerId, OtherPlayer->RootComponent);
}

bool APlayerPawn::CanCollideWithPlayer(APlayerPawn* OtherPlayer)
{
	if (!IsValid(OtherPlayer))
	{
		return false;
	}
	
	return !ThisTickCollisions.Contains(OtherPlayer) && !OtherPlayer->ThisTickCollisions.Contains(this);
}

void APlayerPawn::CollidedWithPlayer(APlayerPawn* OtherPlayer)
{
	CHECK_PTR_UOBJECT(OtherPlayer);
	
	if (CurrentPlayerState != EPlayerState::Normal && OtherPlayer->CurrentPlayerState != EPlayerState::Normal)
	{
		return;
	}
	
	ThisTickCollisions.AddUnique(OtherPlayer);
	OtherPlayer->ThisTickCollisions.AddUnique(this);
	
	HandleVerticalCollision(OtherPlayer);
}

void APlayerPawn::HandleVerticalCollision(APlayerPawn* OtherPlayer)
{
	CHECK_PTR_UOBJECT(OtherPlayer);
	
	if (CurrentInput.Y * OtherPlayer->CurrentInput.Y >= 0)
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
	ThisTickCollisions.AddUnique(OtherPlayer);
	OtherPlayer->ThisTickCollisions.AddUnique(this);
	
	if (!CanCollideSideJumpWithPlayer(OtherPlayer))
	{
		COUCH_LOG_WARNING("Cannot collide with player", SHOW_PAWN_JUMPS);
		return;
	}
	RegisterCollideSideJumpWithPlayer(OtherPlayer);
	COUCH_LOG_WARNING("Can collide with player", SHOW_PAWN_JUMPS);
	
	CHECK_PTR_UOBJECT(OtherPlayer);
	CHECK_PTR(OtherPlayer->CurrentRailStartPoint);
	CHECK_PTR(OtherPlayer->CurrentRailStartPoint->SectionOwner);
	CHECK_PTR(CurrentRailStartPoint);
	CHECK_PTR(CurrentRailStartPoint->SectionOwner);
	
	// They are on the same rail
	if (CurrentRailStartPoint == OtherPlayer->CurrentRailStartPoint)
	{
		return;
	}
	// They are on the same rail but not the same module
	if (CurrentRailStartPoint->NextPoint == OtherPlayer->CurrentRailStartPoint ||
		OtherPlayer->CurrentRailStartPoint->NextPoint == CurrentRailStartPoint)
	{
		return;
	}
	
	// Kill both players if they are both side jumping
	if (CurrentPlayerState == EPlayerState::SideJumping && OtherPlayer->CurrentPlayerState == EPlayerState::SideJumping)
	{
		COUCH_LOG_WARNING("Kill both player from side jump collision", SHOW_PAWN_DIES);
		OtherPlayer->Die();
		Die();
		return;
	}
	
	bool bMakeOtherJump = CurrentPlayerState == EPlayerState::SideJumping && (OtherPlayer->CurrentPlayerState == EPlayerState::Normal);
	bool bMakeMeJump = OtherPlayer->CurrentPlayerState == EPlayerState::SideJumping && (CurrentPlayerState == EPlayerState::Normal);
	
	bool IsOtherOnRight = OtherPlayer->GetActorLocation().Y > GetActorLocation().Y;
	
	if (bMakeOtherJump)
	{
		int32 PointIndex = OtherPlayer->CurrentRailStartPoint->RailIndex + (IsOtherOnRight ? 1 : -1); 
		float JumpY = OtherPlayer->CurrentRailStartPoint->SectionOwner->GetLocalPositionForIndex(0, PointIndex).Y;
		OtherPlayer->JumpYTarget = JumpY;
		COUCH_LOG_WARNING("Make other jump", SHOW_PAWN_JUMPS);
		OtherPlayer->InitSideJump();
	}
	else if (bMakeMeJump)
	{
		int32 PointIndex = CurrentRailStartPoint->RailIndex + (IsOtherOnRight ? -1 : 1); 
		float JumpY = CurrentRailStartPoint->SectionOwner->GetLocalPositionForIndex(0, PointIndex).Y;
		JumpYTarget = JumpY;
		COUCH_LOG_WARNING("Make me jump", SHOW_PAWN_JUMPS);
		InitSideJump();
	}
	
	TriggerCollisionEffect(OtherPlayer);
}

bool APlayerPawn::CanCollideSideJumpWithPlayer(APlayerPawn* OtherPlayer)
{
	if (!IsValid(OtherPlayer))
	{
		return false;
	}
	
	return !ThisSideJumpCollisions.Contains(OtherPlayer) && !OtherPlayer->ThisSideJumpCollisions.Contains(this);
}

void APlayerPawn::RegisterCollideSideJumpWithPlayer(APlayerPawn* OtherPlayer)
{
	CHECK_PTR_UOBJECT(OtherPlayer);
	
	ThisSideJumpCollisions.AddUnique(OtherPlayer);
	OtherPlayer->ThisSideJumpCollisions.AddUnique(this);
}

void APlayerPawn::ClearJumpRegister()
{
	for (int i = ThisSideJumpCollisions.Num()-1; i > -1; --i)
	{
		APlayerPawn* OtherPlayer = ThisSideJumpCollisions[i];
		
		if (IsValid(OtherPlayer))
		{
			OtherPlayer->RemoveFromRegister(this);
		}
		
		if (ThisSideJumpCollisions.Contains(OtherPlayer))
		{
			ThisSideJumpCollisions.Remove(OtherPlayer);
		}
	}
}

void APlayerPawn::RemoveFromRegister(APlayerPawn* OtherPlayer)
{
	if (ThisSideJumpCollisions.Contains(OtherPlayer))
	{
		ThisSideJumpCollisions.Remove(OtherPlayer);
	}
}

// ----- Setup ----- \\

void APlayerPawn::GetSubsystems()
{
	EnsureRailSubsystem();
	CHECK_PTR_UOBJECT(GetGameInstance())
	EffectSubsystem = GetGameInstance()->GetSubsystem<UEffectSubsystem>();
}

void APlayerPawn::SetBaseVariables()
{
	ChoosenDirection = ERailNodeConnection::Front;
	canJump = true;
	CurrentTimeOverModule = 0.0f;
	bIsRespawning = false;
	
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

URailSectionSubsystem* APlayerPawn::EnsureRailSubsystem()
{
	CHECK_WORLD(nullptr)
	
	if (IsValid(RailSubsystem))
	{
		return RailSubsystem;
	}
	
	return  RailSubsystem = GetWorld()->GetSubsystem<URailSectionSubsystem>();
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

bool APlayerPawn::JumpInput()
{
	if (CurrentDirection != ERailNodeConnection::Front && CurrentDirection != ERailNodeConnection::HalfForward
		&& CurrentDirection != ERailNodeConnection::SmallForward)
	{
		return true;
	}

	if ((CurrentPlayerState == EPlayerState::Normal))
	{
		switch (ChoosenDirection)
		{
		case ERailNodeConnection::Left:
		case ERailNodeConnection::Right:
			return CanSideJump(ChoosenDirection, false);
		default:
			return CanForwardJump();
		}
	}
	
	return false;
}

// ----- States ----- \\

// ----- Tick

void APlayerPawn::HandleJump(float DeltaTime)
{
	FVector CurrentLocation = GetActorLocation();

	CurrentJumpTimer += DeltaTime;
	float Weight = CurrentJumpTimer / PlayerSettings->JumpParameters.JumpDuration;
	float HeightOffset = PlayerSettings->JumpParameters.JumpCurve->GetFloatValue(Weight);
	float Height = StartHeight + HeightOffset * PlayerSettings->JumpParameters.MaxJumpHeight;

	FVector Dir = FVector::ForwardVector;
	FVector Vel = Dir * CurrentPhaseSpeed;

	CurrentLocation += Vel * DeltaTime;
	CurrentLocation.Z = Height;

	SetActorLocation(CurrentLocation, true);

	if (Height < StartHeight - PosOffset.Z - PlayerSettings->JumpParameters.JumpHeightDeath)
	{
		COUCH_LOG_WARNING("Die form handle jump, height is too low", SHOW_PAWN_DIES);
		CEOnLand();
		Die(1);
	}
}

void APlayerPawn::HandleSideJump(float DeltaTime)
{
	CHECK_PTR(CurrentRailStartPoint);
	CHECK_PTR(CurrentRailStartPoint->SectionOwner);
	
	FVector CurrentLocation = GetActorLocation();

	CurrentJumpTimer += DeltaTime;
	float Weight = CurrentJumpTimer / PlayerSettings->JumpParameters.JumpDuration;
	float HeightOffset = PlayerSettings->JumpParameters.JumpCurve->GetFloatValue(Weight);
	float Height = StartHeight + HeightOffset * PlayerSettings->JumpParameters.MaxJumpHeight;

	FVector Dir = FVector::ForwardVector;
	FVector Vel = Dir * CurrentPhaseSpeed;

	CurrentLocation += Vel * DeltaTime;
	CurrentLocation.Z = Height;

	float YStart = CurrentRailStartPoint->PointPosition.Y + CurrentRailStartPoint->SectionOwner->GetActorLocation().Y;
	CurrentLocation.Y = FMath::Lerp(YStart, JumpYTarget, Weight);
	
	SetActorLocation(CurrentLocation, true);

	if (Height < StartHeight - PosOffset.Z - PlayerSettings->JumpParameters.JumpHeightDeath)
	{
		COUCH_LOG_WARNING("Die from handle side jump, height is too low", SHOW_PAWN_DIES);
		CEOnLand();
		Die(1);
	}
}

void APlayerPawn::FloatingMovement(float DeltaTime)
{
	bIsFloating = true;
	
	CHECK_PTR(CurrentRailStartPoint);
	CHECK_PTR(CurrentRailStartPoint->SectionOwner);
	CHECK_PTR(CurrentRailStartPoint->NextPoint);
	CHECK_PTR(CurrentRailStartPoint->NextPoint->SectionOwner);
	
	FVector StartWorldPos = CurrentRailStartPoint->GetWorldPosition();
	FVector EndWorldPos = CurrentRailStartPoint->NextPoint->GetWorldPosition();
	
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

bool APlayerPawn::TryGetPointPointers(FRailModulePoint* RailPoint, ERailNodeConnection Direction)
{
	if (!RailPoint)
	{
		return false;
	}
	
	if (!RailPoint->DoesConnectionsInclude(Direction))
	{
		return false;
	}
	
	CurrentRailStartPoint = RailPoint;
	CurrentRailEndPoint = RailPoint->Points[Direction];
	CurrentRailSpline = RailPoint->Splines[Direction];
	CurrentDirection = Direction;
	
	return true;
}

void APlayerPawn::SetupRailPoints(FRailModulePoint* RailPoint, ERailNodeConnection Direction)
{
	if (!RailPoint)
	{
		COUCH_LOG_WARNING("RailPoint is null, calling Die", SHOW_PAWN_DIES);
		Die();
		return;
	}

	CurrentRailStartPoint = RailPoint;
	CurrentRailEndPoint = nullptr;
	CurrentRailSpline = nullptr;
	CurrentDirection = ERailNodeConnection::None;

	// If it doesn't have the Direction, go through the priorities
	if (!TryGetPointPointers(RailPoint, Direction))
	{
		COUCH_LOG_WARNING("For loop to get point", SHOW_PAWN_SETUP_POINT);
		for (ERailNodeConnection ConnectionToTest : Priorities)
		{
			if (TryGetPointPointers(RailPoint, ConnectionToTest))
			{
				COUCH_LOG_WARNING("Point found in loop", SHOW_PAWN_SETUP_POINT);
				break;
			}
		}
	}
	else
	{
		COUCH_LOG_WARNING("First try valid", SHOW_PAWN_SETUP_POINT);
	}

	if (IsValid(CurrentRailSpline))
	{
		COUCH_LOG_WARNING("Spline found, no longer floating", SHOW_PAWN_SETUP_POINT);
		bIsFloating = false;
	}
	else
	{
		COUCH_LOG_WARNING("Spline null", SHOW_PAWN_SETUP_POINT);
		//if (CurrentPlayerState != EPlayerState::Dead)
		//if (!bIsFloating) // Can have infinite loop
		//if (CurrentPlayerState != EPlayerState::Dead || !bIsFloating) // Can have infinite loop
		//if (!bIsRespawning) // Infinite loop
		if (CurrentPlayerState != EPlayerState::Dead)
		{
			if (bIsRespawning)
			{
				bIsFloating = true;
			}
			else
			{
				COUCH_LOG_WARNING("Spline null & not dead, colling die", SHOW_PAWN_DIES);
				Die();
			}
			return;
		}
	}
	
	if (EnsureRailSubsystem())
	{
		RailSubsystem->PlayerReachedNewPoint(PlayerId, *CurrentRailStartPoint, this);
	}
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

	CEOnJump();
	
	CHECK_PTR(EffectSubsystem, true)

	EffectSubsystem->TriggerEffect(EEffects::JumpStart, GetActorLocation() + FootsPositionOffset, FVector(1),
	                               FRotator::ZeroRotator, PlayerId);

	return true;
}

bool APlayerPawn::CanSideJump(ERailNodeConnection jumpDirection, bool forcedMovement)
{
	if (CurrentPlayerState != EPlayerState::Normal) return false;
	
	bool bJump = CanSideJumpOnPoint(*CurrentRailStartPoint, jumpDirection, JumpYTarget);
	
	if (bJump)
	{
		InitSideJump();
	}
	
	return bJump;
}

bool APlayerPawn::CanSideJumpOnPoint(FRailModulePoint& Point, ERailNodeConnection Direction, float& EndJumpY)
{
	FRailModulePoint* CandidatePoint = nullptr;
	ERailNodeConnection WallDirection;
	
	if (Direction == ERailNodeConnection::Left)
	{
		CandidatePoint = Point.LeftPoint;
		WallDirection = ERailNodeConnection::WallRight;

		if (Point.DoesConnectionsInclude(ERailNodeConnection::WallLeft))
		{
			return false;
		}
	}
	else if (Direction == ERailNodeConnection::Right)
	{
		CandidatePoint = Point.RightPoint;
		WallDirection = ERailNodeConnection::WallLeft;

		if (Point.DoesConnectionsInclude(ERailNodeConnection::WallRight))
		{
			return false;
		}
	}
	else
	{
		return false;
	}

	if (!CandidatePoint)
	{
		return false;
	}

	if (!IsValid(CandidatePoint->SectionOwner))
	{
		return false;
	}
	
	if (CandidatePoint->DoesConnectionsInclude(WallDirection))
	{
		return false;
	}
	
	EndJumpY = CandidatePoint->PointPosition.Y + CandidatePoint->SectionOwner->GetActorLocation().Y;
	return true;
}

void APlayerPawn::InitSideJump()
{
	StartHeight = GetActorLocation().Z;
	CurrentJumpTimer = 0;
	CurrentPlayerState = EPlayerState::SideJumping;
	
	CEOnJump();
	
	CHECK_PTR(EffectSubsystem)

	EffectSubsystem->TriggerEffect(EEffects::JumpStart, GetActorLocation() + FootsPositionOffset, 
		FVector(1), FRotator::ZeroRotator, PlayerId);
}

// ----- Respawn

void APlayerPawn::RespawnPlayer()
{
	GetWorldTimerManager().ClearTimer(RespawnTimerHandle);

	SetActorEnableCollision(true);
	SetActorHiddenInGame(false);

	bIsRespawning = true;
	CurrentPlayerState = EPlayerState::Normal;

	if (ResetTimerHandle.IsValid())
	{
		ResetTimerHandle.Invalidate();
	}

	GetWorldTimerManager().SetTimer(FinishRespawnTimerHandle, this, &APlayerPawn::FinishRespawn, 
		PC->IntangibleTimer,false);
}

void APlayerPawn::RespawnMovements(float DeltaTime)
{
	if (!ComputeGameZone(DeltaTime))
	{
		ApplyBaseForces(DeltaTime);
	}
	
	if (bIsFloating)
	{
		FloatingMovement(DeltaTime);
	}
	else
	{
		HandlePhysicNormalMovement(DeltaTime);
	}
}

void APlayerPawn::FinishRespawn()
{
	// If we have a spline, we are on rails and consider as safe
	if (CurrentRailSpline)
	{
		SetInvincibility(false);
		
		bIsRespawning = false;
		//CurrentPlayerState = EPlayerState::Normal;
	}
	// Else we are probably still floating, so delay the respawn
	else
	{
		RespawnPlayer();
	}
}

bool APlayerPawn::CanPointBeUsedForRespawn(FRailModulePoint* Point)
{
	const TArray<ERailNodeConnection> filter = {
		ERailNodeConnection::Front,
		ERailNodeConnection::Left,
		ERailNodeConnection::Right
	};
	
	for (int i = 0; i < PlayerSettings->RespawnParameters.MaxNumberOfEmptyModules; ++i)
	{
		CHECK_PTR(Point, false)
		
		// If there is at least 1 connection
		if (!Point->GetConnectionsAsArray(filter, true).IsEmpty())
		{
			// Don't change
			return true;
		}
		
		Point = Point->NextPoint;
	}
	
	return false;
}

// ----- Other

void APlayerPawn::Die(int32 NumModulesToSkip)
{
	CHECK_PTR(CurrentRailStartPoint);
	CHECK_PTR(CurrentRailStartPoint->NextPoint);
	CHECK_PTR_UOBJECT(PC);
	CHECK_PTR_UOBJECT(PlayerSettings);
	
	SetInvincibility(true);
	
	PC->UpdateScore(PC->PlayerScore * (1 - (PlayerSettings->DieLostPercentage / 100.0f)));
	
	CurrentTimeOverModule = 0.0f;
	
	SetActorEnableCollision(false);
	SetActorHiddenInGame(true);

	CurrentPlayerState = EPlayerState::Dead;

	GetWorldTimerManager().SetTimer(RespawnTimerHandle, this, &APlayerPawn::RespawnPlayer, PlayerSettings->RespawnParameters.RespawnDelay);
	
	// Check if there is too much void in front
	FRailModulePoint* DeathPoint = CurrentRailStartPoint;
	
	for (int i = 0; i < NumModulesToSkip + PlayerSettings->RespawnParameters.NumberOfModuleToSkipAtRespawn; ++i)
	{
		CHECK_PTR(DeathPoint)
		
		DeathPoint = DeathPoint->NextPoint;
	}
	
	TArray<FRailModulePoint*> PointsToTest = {
		DeathPoint,
		DeathPoint->RightPoint,
		DeathPoint->LeftPoint
	};
	
	FRailModulePoint* RespawnPoint = DeathPoint;
	
	for (FRailModulePoint* Point : PointsToTest)
	{
		if (Point && CanPointBeUsedForRespawn(Point))
		{
			RespawnPoint = Point;
			break;
		}
	}
	
	SetupRailPoints(RespawnPoint, ChoosenDirection);
	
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
	
	ERailNodeConnection Direction;
	
	FVector WorldPointPos = LandingRailModulePoint->GetWorldPosition();
	// If close enough to point, use chosen direction, else use the spline we landed on
	FVector2D PointXY = {WorldPointPos.X, WorldPointPos.Y};
	FVector2D MyXY = {GetActorLocation().X, GetActorLocation().Y};
	if (FVector2D::DistSquared(PointXY, MyXY) > PlayerSettings->JumpParameters.JumpDistanceError * PlayerSettings->JumpParameters.JumpDistanceError)
	{
		Direction = LandingRailModulePoint->FindConnectionOfSpline(Spline);
	}
	else
	{
		Direction = ChoosenDirection;
	}
	
	if (Direction == ERailNodeConnection::None)
	{
		COUCH_LOG_WARNING("Direction is none", SHOW_PAWN_WARNINGS);
		return;
	}
	
	CurrentPlayerState = EPlayerState::Normal;
	
	CurrentSpeed = CurrentPhaseSpeed;
	
	ClearJumpRegister();
	
	CEOnLand();
	
	COUCH_LOG_WARNING("Call setup from rail hit", SHOW_PAWN_WARNINGS);
	SetupRailPoints(LandingRailModulePoint, Direction);

	CHECK_PTR(EffectSubsystem)

	EffectSubsystem->TriggerEffect(EEffects::JumpEnd, GetActorLocation(), FVector(1), FRotator::ZeroRotator, PlayerId);
}

void APlayerPawn::SetInvincibility(bool bInvincible, bool bStartTimer)
{
	CHECK_PTR_UOBJECT(PC)
	CHECK_PTR_UOBJECT(PC->PlayerMaterial)
	CHECK_PTR_UOBJECT(PC->HUDShootRail)
	CHECK_PTR_UOBJECT(PC->HUDShootRail->CrossHair)
	
	float Opacity = bInvincible ? 0.5f : 1.0f;
	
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

// ----- Debug ----- \\

void APlayerPawn::PrintCurrentSection()
{
	EnsureRailSubsystem();
	CHECK_PTR_UOBJECT(RailSubsystem);
	
	COUCH_LOG_WARNING(
		FString::Printf(TEXT("Current section index : %d"), 
			RailSubsystem->PlayersToSection[PlayerId]), 
		true)
}