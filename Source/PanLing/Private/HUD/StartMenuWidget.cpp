// Fill out your copyright notice in the Description page of Project Settings.


#include "HUD/StartMenuWidget.h"
#include "Components/Button.h"
#include "Game/PanLingPlayerController.h"

void UStartMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (StartGameButton)
	{
		StartGameButton->OnClicked.AddUniqueDynamic(this, &UStartMenuWidget::HandleStartGameClicked);
	}

	if (ContinueButton)
	{
		ContinueButton->OnClicked.AddUniqueDynamic(this, &UStartMenuWidget::HandleContinueClicked);
	}

	if (QuitButton)
	{
		QuitButton->OnClicked.AddUniqueDynamic(this, &UStartMenuWidget::HandleQuitClicked);
	}
}

void UStartMenuWidget::NativeDestruct()
{
	if (StartGameButton)
	{
		StartGameButton->OnClicked.RemoveDynamic(this, &UStartMenuWidget::HandleStartGameClicked);
	}

	if (ContinueButton)
	{
		ContinueButton->OnClicked.RemoveDynamic(this, &UStartMenuWidget::HandleContinueClicked);
	}

	if (QuitButton)
	{
		QuitButton->OnClicked.RemoveDynamic(this, &UStartMenuWidget::HandleQuitClicked);
	}

	Super::NativeDestruct();
}

void UStartMenuWidget::HandleStartGameClicked()
{
	StartGame();
}

void UStartMenuWidget::HandleContinueClicked()
{
	ContinueGame();
}

void UStartMenuWidget::HandleQuitClicked()
{
	QuitGame();
}

void UStartMenuWidget::StartGame()
{
	if (APanLingPlayerController* PC = GetPanLingController())
	{
		PC->StartGameFromStartMenu();
	}
}

void UStartMenuWidget::ContinueGame()
{
	if (APanLingPlayerController* PC = GetPanLingController())
	{
		PC->ContinueGameFromStartMenu();
	}
}

void UStartMenuWidget::QuitGame()
{
	if (APanLingPlayerController* PC = GetPanLingController())
	{
		PC->QuitGameFromMenu();
	}
}

APanLingPlayerController* UStartMenuWidget::GetPanLingController() const
{
	return Cast<APanLingPlayerController>(GetOwningPlayer());
}
