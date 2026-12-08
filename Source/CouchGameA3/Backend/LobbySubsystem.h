// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "DevSettings.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "LobbySubsystem.generated.h"

class APlayerController;

USTRUCT(BlueprintType)
struct COUCHGAMEA3_API FPartyPlayerInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Party|Player")
	int32 PartyPlayerIndex = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly, Category = "Party|Player")
	EInputScheme Scheme = EInputScheme::KeyboardA;

	UPROPERTY(BlueprintReadOnly, Category = "Party|Player")
	FInputSchemeMapping SchemeMapping;

	UPROPERTY(BlueprintReadOnly, Category = "Party|Player")
	FKey TriggerKey;

	UPROPERTY(BlueprintReadOnly, Category = "Party|Player")
	int32 DeviceId = INDEX_NONE;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FiveParams(FOnPartyPlayerJoined,
	int32, PartyPlayerIndex,
	EInputScheme, Scheme,
	FInputSchemeMapping, SchemeMapping,
	FKey, TriggerKey,
	int32, DeviceId);

/**
 * 
 */
UCLASS()
class COUCHGAMEA3_API ULobbySubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	bool NotifyKeyboardSchemeInput(EInputScheme Scheme, const FKey& Key, FInputDeviceId Device);

	UFUNCTION(BlueprintCallable, Category = "Party|Lobby")
	void OpenJoining();

	UFUNCTION(BlueprintCallable, Category = "Party|Lobby")
	void CloseJoining();
	
	UFUNCTION(BlueprintCallable, Category = "Party|Lobby")
	void ClearPlayers();
	
	UFUNCTION(BlueprintPure, Category = "Party|Lobby")
	bool IsJoiningOpen() const;

	UFUNCTION(BlueprintPure, Category = "Party|Lobby")
	bool IsPlayerIndexClaimed(int32 PartyPlayerIndex) const;

	UFUNCTION(BlueprintPure, Category = "Party|Lobby")
	int32 GetJoinedPlayerCount() const;
	
	UPROPERTY()
	TMap<int32, FPartyPlayerInfo> JoinedPlayers;

	UPROPERTY(BlueprintAssignable, Category = "Party|Lobby")
	FOnPartyPlayerJoined OnPartyPlayerJoined;
	
	void ClaimPlayerIndex(int32 PartyPlayerIndex, EInputScheme Scheme, const FKey& Key, int32 DeviceId, bool bCreateLocalPlayer);
	
	APlayerController* GetPlayerControllerForScheme(EInputScheme Scheme) const;
	
	bool ClaimNextUnassignedLocalPlayer(ULocalPlayer* LocalPlayer, int32& OutPartyPlayerIndex);
	APlayerController* GetPlayerControllerForPlayerIndex(int32 PartyPlayerIndex) const;
	APlayerController* GetPlayerControllerForHaptic(int32 PartyPlayerIndex) const;
	
	bool NotifyGamepadInput(const FKey& Key, FInputDeviceId Device);

	UFUNCTION(BlueprintCallable)
	APlayerController* GetPlayerControllerForGamepadDevice(int32 DeviceId) const;

	UFUNCTION(BlueprintCallable)
	int32 GetPlayerIdForControllerId(int32 DeviceId) const;
	
	UFUNCTION(BlueprintCallable)
	int32 GetPartyPlayerIndexFromLocalPlayer(const ULocalPlayer* LocalPlayer) const;
	
#if WITH_EDITOR
	bool EnsurePIEPlayers();
#endif
	
private:
	static constexpr int32 MaximumPartyPlayers = 4;

	TSet<int32> ClaimedPlayerIndices;
	TSet<EInputScheme> ClaimedKeyboardSchemes;
	bool bJoiningOpen = false;
	int32 FindFreePartyPlayerIndex() const;
	bool TryClaimInputSource(EInputScheme Scheme, const FKey& Key, int32 DeviceId, int32& OutPartyPlayerIndex);

	void ApplyInputMappingForPlayerIndex(int32 PartyPlayerIndex, ULocalPlayer* LocalPlayer);

	UPROPERTY(Transient)
	TMap<int32, TWeakObjectPtr<ULocalPlayer>> PlayerIndexLocalPlayers;
	
	TMap<int32, int32> GamepadDeviceToPlayerIndex;
	TMap<int32, int32> PartyPlayerIndexToDeviceId;
};
