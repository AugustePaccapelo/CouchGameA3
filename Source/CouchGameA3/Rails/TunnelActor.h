// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TunnelActor.generated.h"

UCLASS()
class COUCHGAMEA3_API ATunnelActor : public AActor
{
	GENERATED_BODY()
	
	// ---------- VARIABLES ---------- \\
	
protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<USceneComponent> RootSceneComp;
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<USceneComponent> PropsContainer;
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<USceneComponent> CrystalsContainer;
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<USceneComponent> Lights;
	
	// ---------- FUNCTIONS ---------- \\
	
public:	
	ATunnelActor();
	
	UFUNCTION(BlueprintCallable)
	virtual void CreateShootables();
};
