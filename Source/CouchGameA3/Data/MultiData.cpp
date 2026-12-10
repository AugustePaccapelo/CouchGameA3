// Fill out your copyright notice in the Description page of Project Settings.


#include "MultiData.h"

UTexture2D* UMultiData::LoadIconTexture(FMultiParameter MultiRef) const
{
	// UE: resolving a soft reference synchronously can block, so call this from UI setup/loading paths.
	return MultiRef.Icon.LoadSynchronous();
}

UMaterialInstance* UMultiData::LoadCursorTexture(FMultiParameter MultiRef) const
{
	// UE: resolving a soft reference synchronously can block, so call this from UI setup/loading paths.
	return MultiRef.CursorImg.LoadSynchronous();
}

USkeletalMesh* UMultiData::LoadSkeletalMesh(FMultiParameter MultiRef) const
{
	// UE: resolving a soft reference synchronously can block, so call this during character setup/loading paths.
	return MultiRef.SkeletalMesh.LoadSynchronous();
}

UTexture* UMultiData::LoadORMTexture(FMultiParameter MultiRef) const
{
	return MultiRef.PlayerOrm.LoadSynchronous();
}

UTexture* UMultiData::LoadPlayerTexture(FMultiParameter MultiRef) const
{
	return MultiRef.PlayerTexture.LoadSynchronous();
}
