// Fill out your copyright notice in the Description page of Project Settings.


#include "HUD/PanLingHUD.h"
#include "HUD/PanLingOverlay.h"
#include "HUD/InventoryWidget.h"
#include "HUD/DialogueWidget.h"
#include "Game/PanLingPlayerController.h"
#include "Characters/PanLingCharacter.h"
#include "Components/InventoryComponent.h"

void APanLingHUD::BeginPlay()
{
	Super::BeginPlay();

	UWorld* World = GetWorld();
	if (!World) return;

	PlayerController = World->GetFirstPlayerController();
	if (!PlayerController) return;

	InitializePanLingOverlay(PlayerController);
	InitializeInventory(PlayerController);
	InitializeDialogue(PlayerController);
}

void APanLingHUD::InitializePanLingOverlay(APlayerController* Controller)
{
	if (PanLingOverlayClass)
	{
		PanLingOverlay = CreateWidget<UPanLingOverlay>(Controller, PanLingOverlayClass);
		PanLingOverlay->AddToViewport();
	}
}

void APanLingHUD::InitializeInventory(APlayerController* Controller)
{
	if (PanLingInventoryClass)
	{
		PanLingInventory = CreateWidget<UInventoryWidget>(Controller, PanLingInventoryClass);
		PanLingInventory->AddToViewport();
		PanLingInventory->SetVisibility(ESlateVisibility::Hidden);

		APanLingCharacter* Character = Cast<APanLingCharacter>(Controller->GetPawn());
		if (!Character) return;
		UInventoryComponent* InventoryComp = Character->FindComponentByClass<UInventoryComponent>();
		if (!InventoryComp) return;

		PanLingInventory->InitializeInventorySlots();
		PanLingInventory->RefreshInventoryUI(InventoryComp);
		PanLingInventory->RefreshEquippedWeaponUI();
		InventoryComp->OnInventoryUpdate.AddDynamic(PanLingInventory, &UInventoryWidget::RefreshInventoryUI);
		InventoryComp->OnEquippedWeaponChanged.AddDynamic(PanLingInventory, &UInventoryWidget::RefreshEquippedWeaponUI);
	}
}

void APanLingHUD::InitializeDialogue(APlayerController* Controller)
{
	if (DialogueWidgetClass)
	{
		DialogueWidget = CreateWidget<UDialogueWidget>(Controller, DialogueWidgetClass);
		DialogueWidget->AddToViewport();
		DialogueWidget->SetVisibility(ESlateVisibility::Hidden);
	}
}