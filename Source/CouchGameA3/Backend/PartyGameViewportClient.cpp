// Fill out your copyright notice in the Description page of Project Settings.


#include "PartyGameViewportClient.h"
#include "LobbySubsystem.h"
#include "DevSettings.h"

void UPartyGameViewportClient::Init(FWorldContext& WorldContext, UGameInstance* OwningGameInstance, bool bCreateNewAudioDevice)
{
	Super::Init(WorldContext, OwningGameInstance, bCreateNewAudioDevice);
	LobbySubsystem = OwningGameInstance ? OwningGameInstance->GetSubsystem<ULobbySubsystem>() : nullptr;
	EnsureSchemeKeysBuilt();
}

bool UPartyGameViewportClient::InputKey(const FInputKeyEventArgs& EventArgs)
{
	EnsureSchemeKeysBuilt();
	if (RouteKeyboardInput(EventArgs)) return true;
	if (EventArgs.Key.IsGamepadKey() && RouteGamepadInput(EventArgs, true)) return true;
	return Super::InputKey(EventArgs);
}

bool UPartyGameViewportClient::InputAxis(const FInputKeyEventArgs& EventArgs)
{
	if (EventArgs.Key.IsGamepadKey() && RouteGamepadInput(EventArgs, false)) return true;
	return Super::InputAxis(EventArgs);
}

bool UPartyGameViewportClient::IsKeyboardRoutingKey(const FKey& Key)
{
	return Key.IsValid() && Key.IsBindableToActions() && Key.IsDigital()
		&& !Key.IsGamepadKey() && !Key.IsMouseButton() && !Key.IsTouch()
		&& !Key.IsAxis1D() && !Key.IsAxis2D() && !Key.IsAxis3D() && !Key.IsGesture();
}

bool UPartyGameViewportClient::RouteInputToController(APlayerController* PlayerController, const FInputKeyEventArgs& EventArgs)
{
	if (!PlayerController) return true;
	FInputKeyEventArgs RoutedEventArgs = EventArgs;
	if (const ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
	{
		RoutedEventArgs.ControllerId = LocalPlayer->GetControllerId();
	}
	PlayerController->InputKey(RoutedEventArgs);
	return true;
}

void UPartyGameViewportClient::EnsureSchemeKeysBuilt()
{
	if (bSchemeKeysBuilt) return;
	SchemeKeys.SetNum(KeyboardSchemeCount);
	for (TSet<FKey>& Keys : SchemeKeys) Keys.Reset();

	TMap<FKey, EInputScheme> KeyOwners;
	const UDevSettings* Settings = GetDefault<UDevSettings>();
	for (const FInputSchemeMapping& SchemeMapping : Settings->InputSchemeMappings)
	{
		const int32 SchemeIndex = static_cast<int32>(SchemeMapping.Scheme);
		if (SchemeIndex < 0 || SchemeIndex >= KeyboardSchemeCount) continue;

		const UInputMappingContext* MappingContext = SchemeMapping.MappingContext.LoadSynchronous();
		if (!MappingContext) continue;

		for (const FEnhancedActionKeyMapping& Mapping : MappingContext->GetMappings())
		{
			const FKey& Key = Mapping.Key;
			if (!IsKeyboardRoutingKey(Key)) continue;
			if (KeyOwners.Contains(Key)) continue;
			KeyOwners.Add(Key, SchemeMapping.Scheme);
			SchemeKeys[SchemeIndex].Add(Key);
		}
	}
	bSchemeKeysBuilt = true;
}
bool UPartyGameViewportClient::RouteKeyboardInput(const FInputKeyEventArgs& EventArgs) const
{
	for (int32 SchemeIndex = 0; SchemeIndex < KeyboardSchemeCount; ++SchemeIndex)
	{
		if (!SchemeKeys[SchemeIndex].Contains(EventArgs.Key)) continue;

		const EInputScheme Scheme = static_cast<EInputScheme>(SchemeIndex);
		if (!LobbySubsystem) return false;

		if (APlayerController* PlayerController = LobbySubsystem->GetPlayerControllerForScheme(Scheme))
		{
			return RouteInputToController(PlayerController, EventArgs);
		}

		return LobbySubsystem->NotifyKeyboardSchemeInput(Scheme, EventArgs.Key, EventArgs.InputDevice);
	}

	return false;
}

bool UPartyGameViewportClient::RouteGamepadInput(const FInputKeyEventArgs& EventArgs, bool bNotifyUnclaimedDevice) const
{
	if (LobbySubsystem)
	{
		if (APlayerController* PlayerController = LobbySubsystem->GetPlayerControllerForGamepadDevice(EventArgs.InputDevice.GetId()))
		{
			return RouteInputToController(PlayerController, EventArgs);
		}

		if (bNotifyUnclaimedDevice)
		{
			LobbySubsystem->NotifyGamepadInput(EventArgs.Key, EventArgs.InputDevice);
		}
	}

	return true;
}
