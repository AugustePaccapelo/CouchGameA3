// Fill out your copyright notice in the Description page of Project Settings.


#include "Rails/TunnelActor.h"

ATunnelActor::ATunnelActor()
{
	PrimaryActorTick.bCanEverTick = false;
	
	RootSceneComp = CreateDefaultSubobject<USceneComponent>("RootSceneComponent");
	SetRootComponent(RootSceneComp);
	PropsContainer = CreateDefaultSubobject<USceneComponent>("PropsContainer");
	PropsContainer->SetupAttachment(RootSceneComp);
	CrystalsContainer = CreateDefaultSubobject<USceneComponent>("CrystalsContainer");
	CrystalsContainer->SetupAttachment(RootSceneComp);
	Lights = CreateDefaultSubobject<USceneComponent>("Lights");
	Lights->SetupAttachment(RootSceneComp);
}