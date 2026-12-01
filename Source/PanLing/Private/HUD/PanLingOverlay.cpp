// Fill out your copyright notice in the Description page of Project Settings.


#include "HUD/PanLingOverlay.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

void UPanLingOverlay::SetHealthBarPercent(float Percent)
{
	if (HealthProgressBar)
	{
		HealthProgressBar->SetPercent(Percent);
	}
}

void UPanLingOverlay::SetStaminaBarPercent(float Percent)
{
	if (StaminaProgressBar)
	{
		StaminaProgressBar->SetPercent(Percent);
	}
}
