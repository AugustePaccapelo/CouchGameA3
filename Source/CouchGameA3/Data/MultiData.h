// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MultiData.generated.h"

/**
 * 
 */


USTRUCT(BlueprintType)
struct FMultiParameter
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ToolTip = "Stable identifier used to select this avatar."))
	FName AvatarId;
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, meta = (ToolTip = "Icon displayed for this avatar."))
	TSoftObjectPtr<UTexture2D> Icon;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "Skeletal mesh used to represent this avatar."))
	TSoftObjectPtr<USkeletalMesh> SkeletalMesh;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "Mesh Texture"))
	TSoftObjectPtr<UTexture> PlayerTexture;		
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "Mesh Texture ORM"))
	TSoftObjectPtr<UTexture> PlayerOrm;	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "Cursor displayed when using this avatar."))
	TSoftObjectPtr<UMaterialInstance> CursorImg;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "Jx to displayed with the cursor when using this avatar."))
	TSoftObjectPtr<UMaterialInstance> JxImg;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "Color displayed on the score when using this avatar."))
	FLinearColor Color = FLinearColor::White;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (ToolTip = "Position for score UI (Don't Touch)"))
	FVector2D ScorePos = FVector2D::ZeroVector;
};
UCLASS()
class COUCHGAMEA3_API UMultiData : public UPrimaryDataAsset
{
	GENERATED_BODY()
	
public :
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FMultiParameter> MultiParameters;
	
	/** Loads the soft icon reference synchronously and returns the resolved texture. */
	UFUNCTION(BlueprintCallable)
	UTexture2D* LoadIconTexture(FMultiParameter MultiRef) const;
	
	/** Loads the soft Texture reference synchronously and returns the resolved texture. */
	UFUNCTION(BlueprintCallable)
	UTexture* LoadPlayerTexture(FMultiParameter MultiRef) const;
	
	/** Loads the soft ORM reference synchronously and returns the resolved texture. */
	UFUNCTION(BlueprintCallable)
	UTexture* LoadORMTexture(FMultiParameter MultiRef) const;

	/** Loads the soft player cursor reference synchronously and returns the resolved texture. */
	UFUNCTION(BlueprintCallable)
	UMaterialInstance* LoadCursorTexture(FMultiParameter MultiRef) const;

	/** Loads the soft player Jx reference synchronously and returns the resolved texture. */
	UFUNCTION(BlueprintCallable)
	UMaterialInstance* LoadJxTexture(FMultiParameter MultiRef) const;

	/** Loads the soft skeletal mesh reference synchronously and returns the resolved mesh. */
	UFUNCTION(BlueprintCallable)
	USkeletalMesh* LoadSkeletalMesh(FMultiParameter MultiRef) const;
};
