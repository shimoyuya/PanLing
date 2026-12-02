// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "StartMenuWidget.generated.h"

class UButton;

/**
 * 开始游戏界面：开始游戏 / 继续游戏 / 退出游戏。
 *
 * WBP 中把按钮命名为 StartGameButton / ContinueButton / QuitButton 即可自动绑定；
 * 也可以手动把按钮 OnClicked 连到 StartGame / ContinueGame / QuitGame。
 */
UCLASS()
class PANLING_API UStartMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 开始新游戏：重置任务并进入游戏 */
	UFUNCTION(BlueprintCallable, Category = "Menu")
	void StartGame();

	/** 继续游戏：暂无存档系统，直接恢复当前关卡 */
	UFUNCTION(BlueprintCallable, Category = "Menu")
	void ContinueGame();

	/** 退出游戏 */
	UFUNCTION(BlueprintCallable, Category = "Menu")
	void QuitGame();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* StartGameButton;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* ContinueButton;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* QuitButton;

	UFUNCTION()
	void HandleStartGameClicked();

	UFUNCTION()
	void HandleContinueClicked();

	UFUNCTION()
	void HandleQuitClicked();

private:
	class APanLingPlayerController* GetPanLingController() const;
};
