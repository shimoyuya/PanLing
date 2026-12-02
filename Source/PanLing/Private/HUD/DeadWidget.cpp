// Fill out your copyright notice in the Description page of Project Settings.


#include "HUD/DeadWidget.h"
#include "Components/Button.h"
#include "Game/PanLingPlayerController.h"

void UDeadWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (RespawnButton)
	{
		RespawnButton->OnClicked.AddUniqueDynamic(this, &UDeadWidget::HandleRespawnClicked);
	}

	if (RestartButton)
	{
		RestartButton->OnClicked.AddUniqueDynamic(this, &UDeadWidget::HandleRestartClicked);
	}

	UE_LOG(LogTemp, Log, TEXT("UDeadWidget: 重生按钮=%s，重开按钮=%s"),
		RespawnButton ? TEXT("已绑定") : TEXT("未找到"),
		RestartButton ? TEXT("已绑定") : TEXT("未找到"));
}

void UDeadWidget::NativeDestruct()
{
	if (RespawnButton)
	{
		RespawnButton->OnClicked.RemoveDynamic(this, &UDeadWidget::HandleRespawnClicked);
	}

	if (RestartButton)
	{
		RestartButton->OnClicked.RemoveDynamic(this, &UDeadWidget::HandleRestartClicked);
	}

	Super::NativeDestruct();
}

void UDeadWidget::HandleRespawnClicked()
{
	RequestRespawn();
}

void UDeadWidget::HandleRestartClicked()
{
	RequestRestartLevel();
}

void UDeadWidget::RequestRespawn()
{
	if (APanLingPlayerController* PC = Cast<APanLingPlayerController>(GetOwningPlayer()))
	{
		PC->RespawnPlayer();
	}
}

void UDeadWidget::RequestRestartLevel()
{
	if (APanLingPlayerController* PC = Cast<APanLingPlayerController>(GetOwningPlayer()))
	{
		PC->RestartLevelAfterDeath();
	}
}
