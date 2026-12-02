#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "QuestTypes.generated.h"

/** 任务类型 */
UENUM(BlueprintType)
enum class EQuestType : uint8
{
	/** 与指定 NPC 完成一次对话 */
	Dialogue UMETA(DisplayName = "对话"),

	/** 击杀指定敌人 */
	Kill UMETA(DisplayName = "杀敌"),

	/** 收集指定物品 */
	Collect UMETA(DisplayName = "收集")
};

/** 任务状态 */
UENUM(BlueprintType)
enum class EQuestState : uint8
{
	Inactive UMETA(DisplayName = "未开始"),
	Active UMETA(DisplayName = "进行中"),
	Completed UMETA(DisplayName = "已完成")
};

/**
 * 任务定义（DataTable 行结构，行名即任务 ID）。
 *
 * 三类任务共用 TargetID：
 * - Dialogue：NPCID（ABaseNPC::NPCID）
 * - Kill    ：EnemyID（AEnemyCharacter::EnemyID）
 * - Collect ：ItemID（FItemData::ItemID / 背包物品 ID）
 */
USTRUCT(BlueprintType)
struct FQuestData : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	FText QuestName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	EQuestType QuestType = EQuestType::Kill;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	FName TargetID;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest", meta = (ClampMin = "1"))
	int32 RequiredCount = 1;
};
