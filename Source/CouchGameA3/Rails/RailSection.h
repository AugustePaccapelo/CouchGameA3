// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RailSection.generated.h"

class USplineTreeComponent;

// ---------- STRUCTS ---------- \\

UENUM(BlueprintType, Category="Rails", meta=(Bitflags, UseEnumValuesAsMaskValuesInEditor="true"))
enum class ERailNodeConnection : uint8
{
	None = 0 UMETA(Hidden),
	Front = 1 << 0,
	Right = 1 << 1,
	Left = 1 << 2,
	HalfForward = 1 << 3,
	SmallForward = 1 << 4,
	WallRight = 1 << 5,
	WallLeft = 1 << 6
};
ENUM_CLASS_FLAGS(ERailNodeConnection)

USTRUCT(Blueprintable)
struct FRailNodeInfos
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rails", 
		meta=(Bitmask, BitmaskEnum="/Script/CouchGameA3.ERailNodeConnection"))
	int32 Connections = 1<<0;
	
	bool DoesConnectionsInclude(const ERailNodeConnection Connection);
};

USTRUCT(Blueprintable)
struct FRailModuleInfos
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rails")
	TArray<FRailNodeInfos> Nodes;
};

// ---------- CLASS ---------- \\

UCLASS()
class COUCHGAMEA3_API ARailSection : public AActor
{
	GENERATED_BODY()
	
	// ---------- VARIABLES ---------- \\
	
private:
	/**
	 * Only used in editor to update number of rail, no use in code
	 */
	UPROPERTY(EditAnywhere, Category="Rails", meta=(ToolTip="Base number of rails"))
	int32 NumRails = 4;
	
	/**
	 * Only used in editor to update number of rail, no use in code
	 */
	UPROPERTY(EditAnywhere, Category="Rails", meta=(ToolTip="Base number of modules"))
	int32 NumModules = 10;
	
protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rails")
	TArray<FRailModuleInfos> Modules;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails")
	TArray<TObjectPtr<USplineTreeComponent>> MainSplines;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails")
	TArray<TObjectPtr<USplineTreeComponent>> SplinesJunctions;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails", meta=(
		Units="cm", ToolTip="The width to use when building the rails"
		))
	float WidthAllowed = 1000;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails", meta=(
		Units="cm", ToolTip="The length to use when building modules"
		))
	float LengthAllowed = 1500;
	
	// ----- Objects ----- \\
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Rails")
	TObjectPtr<USceneComponent> RailSplineTreeContainer;
	
	// ---------- FUNCTIONS ---------- \\
	
	// ----- Built-in ----- \\
	
public:	
	ARailSection();
	
protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	
	// ----- Editor ----- \\
	
#if WITH_EDITOR
	virtual void PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
	
	// ----- Splines ----- \\
	
protected:
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category="Rails")
	void CreateBaseSplines();
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category="Rails")
	void BuildSplinesJunctions();
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category="Rails")
	void BuildSplineMeshes();
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category="Rails")
	void ClearSplinesJunctions();
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category="Rails")
	USplineTreeComponent* CreateSplineTreeComponent(FName ComponentName);
};