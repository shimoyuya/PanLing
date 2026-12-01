// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "InteractInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UInteractInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class PANLING_API IInteractInterface
{
	GENERATED_BODY()

public:
	virtual void Interact(class ABaseNPC* NPC);

	/** 离开 NPC 交互范围时调用；NPC 为离开的那一个 */
	virtual void InteractEnd(class ABaseNPC* NPC);
};
