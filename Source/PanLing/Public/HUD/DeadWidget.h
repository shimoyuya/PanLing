// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DeadWidget.generated.h"

class UButton;

/**
 * 玩家死亡界面。
 *
 * 在 WBP 里放一个名为 RespawnButton 的 UButton 即可绑定“原地重生”，
 * 再放一个名为 RestartButton 的 UButton 即可绑定“重开关卡”。
 * 也可以把任意按钮的 OnClicked 手动连到 RequestRespawn / RequestRestartLevel。
 */
UCLASS()
class PANLING_API UDeadWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 点击重生：由 PlayerController 执行重生（回满属性、恢复碰撞/状态、传送回 PlayerStart） */
	UFUNCTION(BlueprintCallable, Category = "Death")
	void RequestRespawn();

	/** 点击重开：重新加载当前关卡 */
	UFUNCTION(BlueprintCallable, Category = "Death")
	void RequestRestartLevel();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** WBP 中添加同名按钮即可自动绑定（可选绑定，方便先做布局后加按钮） */
	UPROPERTY(meta = (BindWidgetOptional))
	UButton* RespawnButton;

	/** 重开关卡按钮；WBP 中添加同名按钮即可自动绑定 */
	UPROPERTY(meta = (BindWidgetOptional))
	UButton* RestartButton;

	UFUNCTION()
	void HandleRespawnClicked();

	UFUNCTION()
	void HandleRestartClicked();
};
