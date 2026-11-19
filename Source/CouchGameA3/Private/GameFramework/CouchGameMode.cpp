// Fill out your copyright notice in the Description page of Project Settings.


#include "GameFramework/CouchGameMode.h"

#include "CouchGameA3/HUD_Game.h"
#include "CouchGameA3/PC_ShootRail.h"
#include "CouchGameA3/Backend/LobbySubsystem.h"
#include "GameFramework/PlayerPawn.h"

ACouchGameMode::ACouchGameMode()
{ 
	DefaultPawnClass = APlayerPawn::StaticClass();
	PlayerControllerClass = APC_ShootRail::StaticClass();
	HUDClass = AHUD_Game::StaticClass();
}

void ACouchGameMode::BeginPlay()
{
	Super::BeginPlay();
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (ULobbySubsystem* LobbySubsystem = GameInstance->GetSubsystem<ULobbySubsystem>())
		{
			const int32 ExtraPlayersToCreate = LobbySubsystem->GetJoinedPlayerCount() - 1;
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
#if WITH_EDITOR
			if (LobbySubsystem->GetJoinedPlayerCount() == 0)
			{
				LobbySubsystem->EnsurePIEPlayers();
			}
#endif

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


void ACouchGameMode::UpdateMaxPlayerScreen_Implementation(int32 NbScreen)
{
	if (NbScreen == 1)
	{
		GetGameInstance()->GetGameViewportClient()->SetForceDisableSplitscreen(true);
	}
	else
	{
		GetGameInstance()->GetGameViewportClient()->SetForceDisableSplitscreen(false);
		GetGameInstance()->GetGameViewportClient()->MaxSplitscreenPlayers=NbScreen;
		GetGameInstance()->GetGameViewportClient()->UpdateActiveSplitscreenType();
	}
}


void ACouchGameMode::DisplayEndScreen_Implementation()
{
	
}
