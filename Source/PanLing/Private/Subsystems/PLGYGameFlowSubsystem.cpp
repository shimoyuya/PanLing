// Fill out your copyright notice in the Description page of Project Settings.


#include "Subsystems/PLGYGameFlowSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

UPLGYGameFlowSubsystem* UPLGYGameFlowSubsystem::Get(const UObject* WorldContextObject)
{
	if (!GEngine || !WorldContextObject)
	{
		return nullptr;
	}

	if (const UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull))
	{
		if (UGameInstance* GameInstance = World->GetGameInstance())
		{
			return GameInstance->GetSubsystem<UPLGYGameFlowSubsystem>();
		}
	}

	return nullptr;
}

void UPLGYGameFlowSubsystem::RequestStartMenu()
{
	bStartMenuRequested = true;
}

bool UPLGYGameFlowSubsystem::ConsumeStartMenuRequest()
{
	const bool bRequested = bStartMenuRequested;
	bStartMenuRequested = false;
	return bRequested;
}
