// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CouchGameMode.generated.h"

class APlayerPawn;
/**
 * 
 */



USTRUCT(BlueprintType)
struct FSlotsParams
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector2D OldS = FVector2D(0.0f, 0.0f);	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector2D NewS = FVector2D(0.0f, 0.0f);	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector2D OldT = FVector2D(0.0f, 0.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector2D NewT = FVector2D(0.0f, 0.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 index = 0; 

};


UCLASS()
class COUCHGAMEA3_API ACouchGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	ACouchGameMode();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minigame|Players",
		meta = (ToolTip = "Respawns players after death instead of removing them from the active set."))
	bool bRespawnOnDeath = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minigame|Players",
		meta = (ToolTip = "Chooses a random cached player start when respawning."))
	bool RespawnAtRandomPlayerStart = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minigame|Players",
		meta = (ClampMin = "0.0", EditCondition = "bRespawnOnDeath", ToolTip = "Seconds to wait before respawning a player after death."))
	float RespawnDelay = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minigame|Players",
		meta = (ClampMin = "0.0", EditCondition = "bRespawnOnDeath", ToolTip = "Seconds to keep a dead pawn before destroying it."))
	float DeadPawnLifetime = 5.0f;

	//Don't forget the UFUNCTION() here, this is the only way the binding will work (plus a compatible signature)
	UFUNCTION()
	void OnPlayerDied(APlayerPawn* Character, AController* DamageInstigator, AActor* DamageCauser);

	
	//We use UPROPERTY here to protect from the GC, Transient is used to prevent the array from being saved to the save game.
	UPROPERTY(Transient)
	TArray<TObjectPtr<APlayerPawn>> ActivePlayerPawns;
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void UpdateMaxPlayerScreen(int32 NbScreen);
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void DisplayEndScreen();
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FSlotsParams> SlotsInfos;

protected:
	
	//Better than post login, here we are sure the pawn is ready
	virtual void FinishRestartPlayer(AController* NewPlayer, const FRotator& StartRotation) override;
	
	/** Caches player starts, applies viewport settings, starts game flow, and prepares the initial pawn set. */
	virtual void BeginPlay() override;

	/** Destroys the dead pawn and restarts the controller after the respawn delay. */
	void CreateNewPlayer(AController* PlayerController);
};
