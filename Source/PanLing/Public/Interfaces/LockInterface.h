// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "LockInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class ULockInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class PANLING_API ILockInterface
{
	GENERATED_BODY()
public:
	virtual FVector GetLockTargetLocation();
	virtual void ShowLockedWidget();
	virtual void HideLockedWidget();
};
