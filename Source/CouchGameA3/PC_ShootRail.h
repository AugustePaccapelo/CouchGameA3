// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "HUD_Game.h"
#include "GameFramework/GameCameraPawn.h"
#include "GameFramework/PlayerController.h"
#include "PC_ShootRail.generated.h"

class APlayerPawn;
class UPlayerVariablesPrimaryDataAsset;

USTRUCT(BlueprintType)
struct FShootParameter
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip="Delay between two shots"))
	float FireRate = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite,  meta = (ToolTip="Speed of the projectile", ForceUnits="cm/s"))
	float ProjectileSpeed = 1.0f;
};
USTRUCT(BlueprintType)
struct FAimParameter
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip="Pixels per second"))
	float XSpeed = 1.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip="Pixels per second"))
	float YSpeed = 1.0f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnShoot, FShootParameter, ShootParam);
/**
 * 
 */
UCLASS()
class COUCHGAMEA3_API APC_ShootRail : public APlayerController
{
	GENERATED_BODY()
public :
	
	// ---------- VARIABLES ---------- \\
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="Struct")
	FShootParameter ShootParam;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="Struct")
	FAimParameter AimParam;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="Shoot")
	bool bIsShooting;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="Handle")
	FTimerHandle ShootDelayHandle;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="HUD")
	AHUD_Game* HUDShootRail;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category="Data")
	UPlayerVariablesPrimaryDataAsset* PlayerVariables;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TEnumAsByte<ECollisionChannel> ChannelToDetect;
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TEnumAsByte<ECollisionChannel> ChannelToShoot;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	AGameCameraPawn* MyCamera;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float PlayerScore;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float ScoreToLoose;
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float IntangibleTimer;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	bool bCanShoot;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TObjectPtr<UMaterialInstanceDynamic> PlayerMaterial;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TObjectPtr<APlayerPawn> MyPlayerPawn;
	
	// ---------- DELEGATES ---------- \\
	
	UPROPERTY( BlueprintAssignable, BlueprintCallable)
	FOnShoot OnShoot;
	
	// ---------- FUNCTIONS ---------- \\
	
	UFUNCTION(BlueprintCallable)
	FHitResult CalculateLineTrace();
	
	UFUNCTION(BlueprintCallable)
	TArray<FHitResult> CalculateSphereTrace(FVector Position, float Radius); 
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void UpdateScore(float NewScore);
	
	// ----- Built-in ----- \\
	
protected:
	virtual void BeginPlay() override;
};
