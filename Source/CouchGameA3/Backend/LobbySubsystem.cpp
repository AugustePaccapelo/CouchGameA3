// Fill out your copyright notice in the Description page of Project Settings.

#include "LobbySubsystem.h"
#include "EnhancedInputSubsystems.h"
#include "Kismet/GameplayStatics.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"


DEFINE_LOG_CATEGORY_STATIC(LogPartyLobby, Log, All);

int32 ULobbySubsystem::FindFreePartyPlayerIndex() const
{
	for (int32 PartyPlayerIndex = 0; PartyPlayerIndex < MaximumPartyPlayers; ++PartyPlayerIndex)
	{
		if (!ClaimedPlayerIndices.Contains(PartyPlayerIndex))
		{
			return PartyPlayerIndex;
		}
	}

	return INDEX_NONE;
}

bool ULobbySubsystem::TryClaimInputSource(EInputScheme Scheme, const FKey& Key, int32 DeviceId, int32& OutPartyPlayerIndex)
{
	OutPartyPlayerIndex = FindFreePartyPlayerIndex();
	if (!bJoiningOpen || OutPartyPlayerIndex == INDEX_NONE)
	{
		return false;
	}

	ClaimPlayerIndex(OutPartyPlayerIndex, Scheme, Key, DeviceId, true);

	return true;
}

bool ULobbySubsystem::NotifyKeyboardSchemeInput(EInputScheme Scheme, const FKey& Key, FInputDeviceId Device)
{
	if (ClaimedKeyboardSchemes.Contains(Scheme))
	{
		return true;
	}

	int32 ClaimedPlayerIndex = INDEX_NONE;
	if (TryClaimInputSource(Scheme, Key, Device.GetId(), ClaimedPlayerIndex))
	{
		ClaimedKeyboardSchemes.Add(Scheme);
	}

	return true;
}

void ULobbySubsystem::OpenJoining()
{
	bJoiningOpen = true;
	UE_LOG(LogPartyLobby, Log, TEXT("Joining opened."));
}

void ULobbySubsystem::CloseJoining()
{
	bJoiningOpen = false;
	UE_LOG(LogPartyLobby, Log, TEXT("Joining closed."));
}

void ULobbySubsystem::ClearPlayers()
{
	JoinedPlayers.Empty();
	ClaimedPlayerIndices.Empty();
	ClaimedKeyboardSchemes.Empty();
	PlayerIndexLocalPlayers.Empty();
	GamepadDeviceToPlayerIndex.Empty();
	PartyPlayerIndexToDeviceId.Empty();
}

bool ULobbySubsystem::IsJoiningOpen() const
{
	return bJoiningOpen;
}

bool ULobbySubsystem::IsPlayerIndexClaimed(int32 PartyPlayerIndex) const
{
	return ClaimedPlayerIndices.Contains(PartyPlayerIndex);
}

int32 ULobbySubsystem::GetJoinedPlayerCount() const
{
	return ClaimedPlayerIndices.Num();
}

void ULobbySubsystem::ClaimPlayerIndex(int32 PartyPlayerIndex, EInputScheme Scheme, const FKey& Key, int32 DeviceId, bool bCreateLocalPlayer)
{
	ClaimedPlayerIndices.Add(PartyPlayerIndex);

	FInputSchemeMapping SchemeMapping;
	GetDefault<UDevSettings>()->TryGetInputSchemeMapping(Scheme, SchemeMapping);

	FPartyPlayerInfo PlayerInfo;
	PlayerInfo.PartyPlayerIndex = PartyPlayerIndex;
	PlayerInfo.Scheme = Scheme;
	PlayerInfo.SchemeMapping = SchemeMapping;
	PlayerInfo.TriggerKey = Key;
	PlayerInfo.DeviceId = DeviceId;
	JoinedPlayers.Add(PartyPlayerIndex, PlayerInfo);

	UE_LOG(LogPartyLobby, Log, TEXT("Player joined - PartyPlayerIndex=%d, Scheme=%d, Key=%s, DeviceId=%d"), PartyPlayerIndex, static_cast<int32>(Scheme), *Key.ToString(), DeviceId);

	OnPartyPlayerJoined.Broadcast(PartyPlayerIndex, Scheme, SchemeMapping, Key, DeviceId);
	if (bCreateLocalPlayer)
	{
		if (!UGameplayStatics::GetPlayerController(GetWorld(), PartyPlayerIndex))
		{
			UGameplayStatics::CreatePlayer(GetWorld(), PartyPlayerIndex, true);
		}
	}

}

bool ULobbySubsystem::NotifyGamepadInput(const FKey& Key, FInputDeviceId Device)
{
	const int32 DeviceId = Device.GetId();
	
	if (GamepadDeviceToPlayerIndex.Contains(DeviceId))
	{
		return false;
	}

	int32 ClaimedPlayerIndex = INDEX_NONE;
	if (TryClaimInputSource(EInputScheme::Gamepad_Xbox, Key, DeviceId, ClaimedPlayerIndex))
	{
		GamepadDeviceToPlayerIndex.Add(DeviceId, ClaimedPlayerIndex);
		PartyPlayerIndexToDeviceId.Add(ClaimedPlayerIndex, DeviceId);
	}
	
	return false;
}

APlayerController* ULobbySubsystem::GetPlayerControllerForGamepadDevice(int32 DeviceId) const
{
	const int32* PartyPlayerIndex = GamepadDeviceToPlayerIndex.Find(DeviceId);
	if (PartyPlayerIndex)
	{
		return GetPlayerControllerForPlayerIndex(*PartyPlayerIndex);
	}

	return nullptr;
}

int32 ULobbySubsystem::GetPlayerIdForControllerId(int32 DeviceId) const
{
	if (!GamepadDeviceToPlayerIndex.Contains(DeviceId))
	{
		return INDEX_NONE;
	}
	
	return GamepadDeviceToPlayerIndex[DeviceId];
}

int32 ULobbySubsystem::GetPartyPlayerIndexFromLocalPlayer(const ULocalPlayer* LocalPlayer) const
{
	if (!LocalPlayer)
	{
		return INDEX_NONE;
	}

	for (const TPair<int32, TWeakObjectPtr<ULocalPlayer>>& Pair : PlayerIndexLocalPlayers)
	{
		if (Pair.Value.Get() == LocalPlayer)
		{
			return Pair.Key;
		}
	}

	return INDEX_NONE;
}

APlayerController* ULobbySubsystem::GetPlayerControllerForScheme(EInputScheme Scheme) const
{
	for (const TPair<int32, FPartyPlayerInfo>& Pair : JoinedPlayers)
	{
		if (Pair.Value.Scheme == Scheme)
		{
			return GetPlayerControllerForPlayerIndex(Pair.Key);
		}
	}

	return nullptr;
}

bool ULobbySubsystem::ClaimNextUnassignedLocalPlayer(ULocalPlayer* LocalPlayer, int32& OutPartyPlayerIndex)
{
	
	OutPartyPlayerIndex = INDEX_NONE;
	if (!LocalPlayer)
	{
		return false;
	}
	for (const TPair<int32, TWeakObjectPtr<ULocalPlayer>>& Pair : PlayerIndexLocalPlayers)
	{
		if (Pair.Value.Get() == LocalPlayer)
		{
			ApplyInputMappingForPlayerIndex(Pair.Key, LocalPlayer);
			OutPartyPlayerIndex = Pair.Key;
			return true;
		}
	}

	for (int32 PartyPlayerIndex = 0; PartyPlayerIndex < MaximumPartyPlayers; ++PartyPlayerIndex)
	{
		if (JoinedPlayers.Contains(PartyPlayerIndex) && !PlayerIndexLocalPlayers.Contains(PartyPlayerIndex))
		{
			
			PlayerIndexLocalPlayers.Add(PartyPlayerIndex, LocalPlayer);
			ApplyInputMappingForPlayerIndex(PartyPlayerIndex, LocalPlayer);
			OutPartyPlayerIndex = PartyPlayerIndex;
			return true;
		}
	}

	return false;
}

void ULobbySubsystem::ApplyInputMappingForPlayerIndex(int32 PartyPlayerIndex, ULocalPlayer* LocalPlayer)
{
	const FPartyPlayerInfo* PlayerInfo = JoinedPlayers.Find(PartyPlayerIndex);
	if (!PlayerInfo || !LocalPlayer)
	{
		return;
	}

	UInputMappingContext* MappingContext = PlayerInfo->SchemeMapping.MappingContext.LoadSynchronous();
	if (!MappingContext)
	{
		return;
	}

	if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
	{
		InputSubsystem->AddMappingContext(MappingContext, 0);
	}
}

APlayerController* ULobbySubsystem::GetPlayerControllerForPlayerIndex(int32 PartyPlayerIndex) const
{
	const TWeakObjectPtr<ULocalPlayer>* LocalPlayer = PlayerIndexLocalPlayers.Find(PartyPlayerIndex);
	if (LocalPlayer && LocalPlayer->IsValid())
	{
		return LocalPlayer->Get()->GetPlayerController(GetWorld());
	}
	return nullptr;
}

APlayerController* ULobbySubsystem::GetPlayerControllerForHaptic(int32 PartyPlayerIndex) const
{
	const int32* DeviceId = PartyPlayerIndexToDeviceId.Find(PartyPlayerIndex);
	if (!DeviceId)
	{
		return nullptr;
	}

	const FInputDeviceId InputDevice =
		FInputDeviceId::CreateFromInternalId(*DeviceId);

	IPlatformInputDeviceMapper& Mapper =
		IPlatformInputDeviceMapper::Get();

	const FPlatformUserId PlatformUser =
		Mapper.GetUserForInputDevice(InputDevice);

	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();

		if (PC &&
			PC->IsLocalController() &&
			PC->GetPlatformUserId() == PlatformUser)
		{
			return PC;
		}
	}

	return nullptr;
}

#if WITH_EDITOR
bool ULobbySubsystem::EnsurePIEPlayers()
{
	if (GetJoinedPlayerCount() > 0)
	{
		return GetJoinedPlayerCount() >= 2;
	}

	UE_LOG(LogPartyLobby, Warning, TEXT("[PIE DIRECT START] Creating fake inputs for editor testing: synthetic KeyboardA -> Player1 and KeyboardB -> Player2 joins will be created. No physical input was received."));

	GamepadDeviceToPlayerIndex.Add(1,0);
	PartyPlayerIndexToDeviceId.Add(0, 1);
	ClaimPlayerIndex(0, EInputScheme::Gamepad_Xbox, FKey(), 1, /*bCreateLocalPlayer=*/false);

	GamepadDeviceToPlayerIndex.Add(2,1);
	PartyPlayerIndexToDeviceId.Add(1, 2);
	ClaimPlayerIndex(1, EInputScheme::Gamepad_Xbox, FKey(), 2, /*bCreateLocalPlayer=*/true);
	/*
	 /!\ CA MARCHE PAS A CAUSE DES DEVICE ID
	 
	ClaimedKeyboardSchemes.Add(EInputScheme::KeyboardA);
	ClaimPlayerIndex(2, EInputScheme::KeyboardA, FKey(), INDEX_NONE, false);
	
	*/
	// Both party records must exist before either local player's controller starts spawning.
	for (int32 PlayerIndex = 0; PlayerIndex < 2; ++PlayerIndex)
	{
		if (!UGameplayStatics::GetPlayerController(GetWorld(), PlayerIndex))
		{
			UGameplayStatics::CreatePlayer(GetWorld(), PlayerIndex, true);
		}
	}

	return GetJoinedPlayerCount() >= 2;
}

#endif