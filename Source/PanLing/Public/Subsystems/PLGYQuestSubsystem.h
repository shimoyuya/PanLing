// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Quests/QuestTypes.h"
#include "PLGYQuestSubsystem.generated.h"

class UDataTable;

/** 任务进度/状态变化（供 UI 绑定） */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnQuestProgressUpdated, FName, QuestID, int32, Progress, int32, RequiredCount);

/** 任务完成 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnQuestCompleted, FName, QuestID);

/** 所有任务被重置（开始新游戏） */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnQuestsReset);

/**
 * 任务系统（GameInstance 子系统：跨关卡保留任务状态）。
 *
 * 任务定义来自 DataTable（行结构 FQuestData，行名即任务 ID）。
 * 默认加载 /Game/Blueprints/Quests/DT_Quests，也可以在蓝图里调用 SetQuestTable 指定。
 *
 * 三类任务的事件来源：
 * - Dialogue：APanLingCharacter 结束对话时上报 NPCID
 * - Kill    ：AEnemyCharacter 死亡时上报 EnemyID
 * - Collect ：UInventoryComponent 成功添加物品时上报 ItemID 与数量
 */
UCLASS()
class PANLING_API UPLGYQuestSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** 任意 WorldContext 对象获取任务子系统（蓝图可用） */
	UFUNCTION(BlueprintCallable, Category = "Quest", meta = (WorldContext = "WorldContextObject"))
	static UPLGYQuestSubsystem* Get(const UObject* WorldContextObject);

	/** 任务进度变化 */
	UPROPERTY(BlueprintAssignable, Category = "Quest")
	FOnQuestProgressUpdated OnQuestProgressUpdated;

	/** 任务完成 */
	UPROPERTY(BlueprintAssignable, Category = "Quest")
	FOnQuestCompleted OnQuestCompleted;

	/** 所有任务被重置 */
	UPROPERTY(BlueprintAssignable, Category = "Quest")
	FOnQuestsReset OnQuestsReset;

	/** 指定任务表（默认自动加载 DT_Quests） */
	UFUNCTION(BlueprintCallable, Category = "Quest")
	void SetQuestTable(UDataTable* InQuestTable);

	/** 开始任务；任务不存在或已完成时返回 false，已在进行中时返回 true */
	UFUNCTION(BlueprintCallable, Category = "Quest")
	bool StartQuest(FName QuestID);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Quest")
	bool IsQuestActive(FName QuestID) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Quest")
	bool IsQuestCompleted(FName QuestID) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Quest")
	EQuestState GetQuestState(FName QuestID) const;

	/** 当前进度（未开始/不存在时为 0） */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Quest")
	int32 GetQuestProgress(FName QuestID) const;

	/** 任务需要的数量（不存在时为 0） */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Quest")
	int32 GetQuestRequiredCount(FName QuestID) const;

	/** 取任务定义 */
	UFUNCTION(BlueprintCallable, Category = "Quest")
	bool GetQuestData(FName QuestID, FQuestData& OutData) const;

	/** 所有进行中的任务 ID */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Quest")
	TArray<FName> GetActiveQuestIDs() const;

	/** 重置所有任务为未开始（开始新游戏时调用） */
	UFUNCTION(BlueprintCallable, Category = "Quest")
	void ResetAllQuests();

	/** 游戏逻辑上报：与 NPC 完成一次对话 */
	void NotifyDialogueFinished(FName NPCID);

	/** 游戏逻辑上报：击杀一个敌人 */
	void NotifyEnemyKilled(FName EnemyID);

	/** 游戏逻辑上报：拾取物品（Amount 为实际进入背包的数量） */
	void NotifyItemCollected(FName ItemID, int32 Amount);

private:
	/** 单个任务的运行时状态 */
	struct FQuestRuntime
	{
		FQuestData Data;
		EQuestState State = EQuestState::Inactive;
		int32 Progress = 0;
	};

	/** 从任务表重建运行时数据（全部重置为未开始） */
	void RebuildFromTable();

	/** 给所有匹配类型与目标的任务增加进度 */
	void AddProgress(EQuestType Type, FName TargetID, int32 Amount);

	/** 标记任务完成并广播 */
	void MarkCompleted(FName QuestID);

	UPROPERTY()
	TObjectPtr<UDataTable> QuestTable = nullptr;

	TMap<FName, FQuestRuntime> RuntimeQuests;
};
