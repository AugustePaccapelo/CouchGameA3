// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "CouchUtilities.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogCouchGame, Log, All)
inline DEFINE_LOG_CATEGORY(LogCouchGame);

#define PRINT_ERRORS

#ifdef PRINT_ERRORS
	#define COUCH_LOG_ERROR(Message) UE_LOG(LogCouchGame, Error, TEXT("%hs : %d : %s"), __FILE__, __LINE__, TEXT(#Message))
#else
	#define COUCH_LOG_ERROR(Message)
#endif

#define CHECK_PTR(Pointer, ...) { \
	if (!Pointer) { \
		COUCH_LOG_ERROR(Pointer) \
		return __VA_ARGS__; \
	} \
}

#define CHECK_PTR_UOBJECT(Pointer, ...) { \
	if (!IsValid(Pointer)) { \
		COUCH_LOG_ERROR(Pointer) \
		return __VA_ARGS__; \
	} \
}

#define CHECK_WORLD(...) CHECK_PTR_UOBJECT(GetWorld(), __VA_ARGS__)

/**
 * 
 */
UCLASS()
class COUCHGAMEA3_API UCouchUtilities : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
	
};
