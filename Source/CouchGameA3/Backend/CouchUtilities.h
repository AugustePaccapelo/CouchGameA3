// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "CouchUtilities.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogCouchGame, Log, All)
inline DEFINE_LOG_CATEGORY(LogCouchGame);

#define PRINT_ERRORS

#ifdef PRINT_ERRORS
	#define COUCH_LOG_ERROR(Message, bPrint) if (bPrint){ \
		UE_LOG(LogCouchGame, Error, TEXT("%s : Line %d : %s"), *CouchGetRelativeFilePath(__FILE__), __LINE__, TEXT(#Message)); \
	}

#else
	#define COUCH_LOG_ERROR(Message)
#endif

#define COUCH_LOG_WARNING(Message, bPrint) if (bPrint){ \
	UE_LOG(LogCouchGame, Warning, TEXT("%s : Line %d : %s"), *CouchGetRelativeFilePath(__FILE__), __LINE__, *FString(Message)); \
}

#define CHECK_PTR(Pointer, ...) { \
	if (!Pointer) { \
		COUCH_LOG_ERROR(Pointer, true) \
		return __VA_ARGS__; \
	} \
}

#define CHECK_PTR_UOBJECT(Pointer, ...) { \
	if (!IsValid(Pointer)) { \
		COUCH_LOG_ERROR(Pointer, true) \
		return __VA_ARGS__; \
	} \
}

#define CHECK_WORLD(...) CHECK_PTR_UOBJECT(GetWorld(), __VA_ARGS__)

inline FString CouchGetRelativeFilePath(const ANSICHAR* FilePath)
{
	FString Path = ANSI_TO_TCHAR(FilePath);

	FPaths::MakePathRelativeTo(
		Path,
		*FPaths::ProjectDir()
	);

	return Path;
}

/**
 * 
 */
UCLASS()
class COUCHGAMEA3_API UCouchUtilities : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
	
};
