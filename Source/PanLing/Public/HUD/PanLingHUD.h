// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "PanLingHUD.generated.h"

class UPanLingOverlay;
class UInventoryWidget;
class UDialogueWidget;
class UQuestWidget;
class UStartMenuWidget;
class UPauseMenuWidget;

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
	void InitializeQuest(APlayerController* Controller);
	void InitializeStartMenu(APlayerController* Controller);
	void InitializePauseMenu(APlayerController* Controller);

	UPROPERTY(EditDefaultsOnly, Category = "PanLing")
	TSubclassOf<UPanLingOverlay> PanLingOverlayClass;

	UPROPERTY(EditDefaultsOnly, Category = "PanLing")
	TSubclassOf<UInventoryWidget> PanLingInventoryClass;

	UPROPERTY(EditDefaultsOnly, Category = "PanLing")
	TSubclassOf<UDialogueWidget> DialogueWidgetClass;

	/** 任务栏控件（WBP_QuestWidget） */
	UPROPERTY(EditDefaultsOnly, Category = "PanLing")
	TSubclassOf<UQuestWidget> QuestWidgetClass;

	/** 开始游戏界面（WBP_StartMenuWidget） */
	UPROPERTY(EditDefaultsOnly, Category = "PanLing")
	TSubclassOf<UStartMenuWidget> StartMenuWidgetClass;

	/** ESC 暂停界面（WBP_PauseMenuWidget） */
	UPROPERTY(EditDefaultsOnly, Category = "PanLing")
	TSubclassOf<UPauseMenuWidget> PauseMenuWidgetClass;

	UPROPERTY()
	UPanLingOverlay* PanLingOverlay;

	UPROPERTY()
	UInventoryWidget* PanLingInventory;

	UPROPERTY()
	UDialogueWidget* DialogueWidget;

	UPROPERTY()
	UQuestWidget* QuestWidget;

	UPROPERTY()
	UStartMenuWidget* StartMenuWidget;

	UPROPERTY()
	UPauseMenuWidget* PauseMenuWidget;

	UPROPERTY()
	class APlayerController* PlayerController;

	FName CurrentDialogueID;

public:
	FORCEINLINE UPanLingOverlay* GetPanLingOverlay() const { return PanLingOverlay; }
	FORCEINLINE UInventoryWidget* GetPanLingInventory() const { return PanLingInventory; }
	FORCEINLINE UDialogueWidget* GetDialogueWidget() const { return DialogueWidget; }
	FORCEINLINE UQuestWidget* GetQuestWidget() const { return QuestWidget; }
	FORCEINLINE UStartMenuWidget* GetStartMenuWidget() const { return StartMenuWidget; }
	FORCEINLINE UPauseMenuWidget* GetPauseMenuWidget() const { return PauseMenuWidget; }
};
