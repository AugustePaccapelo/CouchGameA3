// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "InputMappingContext.h"
#include "DevSettings.generated.h"

/**
 * 
 */

/** Input schemes are project configuration concepts, so they are owned by developer settings. */
UENUM(BlueprintType)
enum class EInputScheme : uint8
{
	KeyboardA,
	Gamepad_Xbox
 };

USTRUCT(BlueprintType)
struct FInputSchemeMapping
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Config, Category = "Input")
	EInputScheme Scheme = EInputScheme::KeyboardA;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Config, Category = "Input")
	TSoftObjectPtr<UInputMappingContext> MappingContext;

	// UI metadata only. The viewport does not inspect this; it is passed through the join event
	// so widgets can choose icons without hardcoding scheme-specific names.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Config, Category = "Input")
	TArray<FString> InputIconNames;
};



UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = " Settings"))
class COUCHGAMEA3_API UDevSettings : public UDeveloperSettings
{
	GENERATED_BODY()
public:
	UDevSettings();

	bool TryGetInputSchemeMapping(EInputScheme Scheme, FInputSchemeMapping& OutMapping) const;

	// UE: UDeveloperSettings exposes this class in Project Settings and persists DefaultConfig values.
	// Array, not map, on purpose: designers can extend this struct with per-scheme metadata
	// without changing every consumer or losing details-panel ordering.
	UPROPERTY(EditAnywhere, Config, Category = "Input Schemes")
	TArray<FInputSchemeMapping> InputSchemeMappings;

};
