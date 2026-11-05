// Fill out your copyright notice in the Description page of Project Settings.


#include "GameFramework/CouchGameMode.h"

#include "CouchGameA3/HUD_Game.h"
#include "CouchGameA3/PC_ShootRail.h"
#include "CouchGameA3/Backend/LobbySubsystem.h"
#include "GameFramework/PlayerPawn.h"
#include "Kismet/GameplayStatics.h"

ACouchGameMode::ACouchGameMode()
{ 
	DefaultPawnClass = APlayerPawn::StaticClass();
	PlayerControllerClass = APC_ShootRail::StaticClass();
	HUDClass = AHUD_Game::StaticClass();
}
void ACouchGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

#if WITH_EDITOR
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (ULobbySubsystem* LobbySubsystem = GameInstance->GetSubsystem<ULobbySubsystem>())
		{
			if (LobbySubsystem->GetJoinedPlayerCount() == 0)
			{
				LobbySubsystem->EnsurePIEPlayers();
			}
		}
	}
#endif
}
void ACouchGameMode::BeginPlay()
{
	Super::BeginPlay();
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (ULobbySubsystem* LobbySubsystem = GameInstance->GetSubsystem<ULobbySubsystem>())
		{
			const int32 ExtraPlayersToCreate = LobbySubsystem->GetJoinedPlayerCount() - 1;
			for (int32 PlayerIndex = 0; PlayerIndex < ExtraPlayersToCreate; ++PlayerIndex)
			{
				GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Yellow,FString::Printf(TEXT("Create player")));
				UE_LOG(LogTemp, Warning, TEXT("create player"))
				// -1 lets the engine assign the next available controller id. Controller id and
				// party player index are independent, the lobby ties a local player to a party
				// slot, not this id, so it doesn't matter which id lands where.
				UGameplayStatics::CreatePlayer(GetWorld(), -1, true);
			}
		}
	}
	//Disable the split screen for now, we will manage it later
	GetGameInstance()->GetGameViewportClient()->SetForceDisableSplitscreen(true);
}

void ACouchGameMode::FinishRestartPlayer(AController* NewPlayer, const FRotator& StartRotation)
{
	Super::FinishRestartPlayer(NewPlayer, StartRotation);

	if (APC_ShootRail* PlayerController = Cast<APC_ShootRail>(NewPlayer))
	{
		if (APlayerPawn* Character = Cast<APlayerPawn>(PlayerController->GetPawn()))
		{
			ActivePlayerPawns.AddUnique(Character);
			
			UGameInstance* GameInstance = GetGameInstance();
			ULobbySubsystem* LobbySubsystem = GameInstance
				? GameInstance->GetSubsystem<ULobbySubsystem>()
				: nullptr;
			if (!LobbySubsystem)
			{
				return;
			}

			int32 PartyPlayerIndex = INDEX_NONE;
			LobbySubsystem->ClaimNextUnassignedLocalPlayer(PlayerController->GetLocalPlayer(), PartyPlayerIndex);
		}
	}
}

void ACouchGameMode::OnPlayerDied(APlayerPawn* Character, AController* DamageInstigator, AActor* DamageCauser)
{
	if (APlayerPawn* PartyCharacter = Cast<APlayerPawn>(Character))
	{
		
		ActivePlayerPawns.Remove(PartyCharacter);

		if (bRespawnOnDeath)
		{
			if (AController* PlayerController = PartyCharacter->GetController())
			{
				if (RespawnDelay <= 0.0f)
				{
					CreateNewPlayer(PlayerController);
				}
				else
				{
					FTimerHandle RespawnTimerHandle;
					FTimerDelegate RespawnDelegate;
					// BindUObject stores the controller argument because timer callbacks must be parameterless;
					// without an argument, we could pass the member function directly to SetTimer.
					RespawnDelegate.BindUObject(this,&ACouchGameMode::CreateNewPlayer,PlayerController);
					GetWorldTimerManager().SetTimer(RespawnTimerHandle, RespawnDelegate,RespawnDelay,false);
				}
			}
			if (IsValid(PartyCharacter))
			{
				const float MinimumRagdollLifetime = bRespawnOnDeath ? RespawnDelay : 0.0f;
				const float RagdollLifetime = FMath::Max(DeadPawnLifetime, MinimumRagdollLifetime);
				//Ensure we'll not use this pointer anymore, we don't know when it'll be destroyed
				PartyCharacter = nullptr;
			}
		}
	}
}

void ACouchGameMode::CreateNewPlayer(AController* PlayerController)
{
	if (!IsValid(PlayerController))
	{
		return;
	}

	if (APawn* DeadPawn = PlayerController->GetPawn())
	{
		PlayerController->UnPossess();
	}

	RestartPlayer(PlayerController);
}