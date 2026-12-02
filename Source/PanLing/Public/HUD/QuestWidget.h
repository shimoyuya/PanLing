// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "QuestWidget.generated.h"

class UTextBlock;
class UPLGYQuestSubsystem;

/**
 * 任务栏：显示所有进行中的任务（任务名 + 进度）。
 *
 * WBP 布局建议：红框内放一个 TextBlock，命名为 QuestListText，
 * C++ 会把“任务名  当前/需求”按行写入；没有绑定文本时不会报错，只打一次警告。
 */
UCLASS()
class PANLING_API UQuestWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 刷新任务列表（蓝图里也可以手动调用） */
	UFUNCTION(BlueprintCallable, Category = "Quest")
	void RefreshQuestList();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** 显示任务列表的多行文本（WBP 中放同名 TextBlock 自动绑定） */
	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* QuestListText;

	UFUNCTION()
	void HandleQuestProgressUpdated(FName QuestID, int32 Progress, int32 RequiredCount);

	UFUNCTION()
	void HandleQuestCompleted(FName QuestID);

	UFUNCTION()
	void HandleQuestsReset();

private:
	UPROPERTY()
	TObjectPtr<UPLGYQuestSubsystem> QuestSubsystem = nullptr;

	/** 缺少 QuestListText 时只警告一次，避免刷屏 */
	bool bWarnedMissingText = false;
};
