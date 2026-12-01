// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "PanLingHUD.generated.h"

class UPanLingOverlay;
class UInventoryWidget;
class UDialogueWidget;

/**
 * 
 */
UCLASS()
class PANLING_API APanLingHUD : public AHUD
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;

private:
	void InitializeInventory(class APlayerController* Controller);
	void InitializePanLingOverlay(APlayerController* Controller);
	void InitializeDialogue(APlayerController* Controller);

	UPROPERTY(EditDefaultsOnly, Category = "PanLing")
	TSubclassOf<UPanLingOverlay> PanLingOverlayClass;

	UPROPERTY(EditDefaultsOnly, Category = "PanLing")
	TSubclassOf<UInventoryWidget> PanLingInventoryClass;

	UPROPERTY(EditDefaultsOnly, Category = "PanLing")
	TSubclassOf<UDialogueWidget> DialogueWidgetClass;

	UPROPERTY()
	UPanLingOverlay* PanLingOverlay;

	UPROPERTY()
	UInventoryWidget* PanLingInventory;

	UPROPERTY()
	UDialogueWidget* DialogueWidget;

	UPROPERTY()
	class APlayerController* PlayerController;

	FName CurrentDialogueID;

public:
	FORCEINLINE UPanLingOverlay* GetPanLingOverlay() const { return PanLingOverlay; }
	FORCEINLINE UInventoryWidget* GetPanLingInventory() const { return PanLingInventory; }
	FORCEINLINE UDialogueWidget* GetDialogueWidget() const { return DialogueWidget; }
};
