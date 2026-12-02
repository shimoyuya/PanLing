// Fill out your copyright notice in the Description page of Project Settings.


#include "HUD/PauseMenuWidget.h"
#include "Components/Button.h"
#include "Game/PanLingPlayerController.h"

void UPauseMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (ReturnToStartMenuButton)
	{
		ReturnToStartMenuButton->OnClicked.AddUniqueDynamic(this, &UPauseMenuWidget::HandleReturnToStartMenuClicked);
	}

	if (ResumeButton)
	{
		ResumeButton->OnClicked.AddUniqueDynamic(this, &UPauseMenuWidget::HandleResumeClicked);
	}

	if (QuitButton)
	{
		QuitButton->OnClicked.AddUniqueDynamic(this, &UPauseMenuWidget::HandleQuitClicked);
	}
}

void UPauseMenuWidget::NativeDestruct()
{
	if (ReturnToStartMenuButton)
	{
		ReturnToStartMenuButton->OnClicked.RemoveDynamic(this, &UPauseMenuWidget::HandleReturnToStartMenuClicked);
	}

	if (ResumeButton)
	{
		ResumeButton->OnClicked.RemoveDynamic(this, &UPauseMenuWidget::HandleResumeClicked);
	}

	if (QuitButton)
	{
		QuitButton->OnClicked.RemoveDynamic(this, &UPauseMenuWidget::HandleQuitClicked);
	}

	Super::NativeDestruct();
}

void UPauseMenuWidget::HandleReturnToStartMenuClicked()
{
	ReturnToStartMenu();
}

void UPauseMenuWidget::HandleResumeClicked()
{
	ResumeGame();
}

void UPauseMenuWidget::HandleQuitClicked()
{
	QuitGame();
}

void UPauseMenuWidget::ReturnToStartMenu()
{
	if (APanLingPlayerController* PC = GetPanLingController())
	{
		PC->ReturnToStartMenu();
	}
}

void UPauseMenuWidget::ResumeGame()
{
	if (APanLingPlayerController* PC = GetPanLingController())
	{
		PC->ResumeGameFromPauseMenu();
	}
}

void UPauseMenuWidget::QuitGame()
{
	if (APanLingPlayerController* PC = GetPanLingController())
	{
		PC->QuitGameFromMenu();
	}
}

APanLingPlayerController* UPauseMenuWidget::GetPanLingController() const
{
	return Cast<APanLingPlayerController>(GetOwningPlayer());
}
