// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PauseMenuWidget.generated.h"

class UButton;

/**
 * ESC 暂停界面：返回开始游戏界面 / 继续游戏 / 退出游戏。
 *
 * WBP 中把按钮命名为 ReturnToStartMenuButton / ResumeButton / QuitButton 即可自动绑定；
 * 也可以手动把按钮 OnClicked 连到 ReturnToStartMenu / ResumeGame / QuitGame。
 */
UCLASS()
class PANLING_API UPauseMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 返回开始界面：重载当前关卡，并在下一关开始时显示开始菜单 */
	UFUNCTION(BlueprintCallable, Category = "Menu")
	void ReturnToStartMenu();

	/** 继续游戏：关闭暂停界面并恢复 */
	UFUNCTION(BlueprintCallable, Category = "Menu")
	void ResumeGame();

	/** 退出游戏 */
	UFUNCTION(BlueprintCallable, Category = "Menu")
	void QuitGame();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* ReturnToStartMenuButton;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* ResumeButton;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* QuitButton;

	UFUNCTION()
	void HandleReturnToStartMenuClicked();

	UFUNCTION()
	void HandleResumeClicked();

	UFUNCTION()
	void HandleQuitClicked();

private:
	class APanLingPlayerController* GetPanLingController() const;
};
