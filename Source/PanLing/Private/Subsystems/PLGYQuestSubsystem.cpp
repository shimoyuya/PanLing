// Fill out your copyright notice in the Description page of Project Settings.


#include "Subsystems/PLGYQuestSubsystem.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

namespace
{
	/** 默认任务表路径（按顺序尝试，第一个存在的会被加载） */
	const TCHAR* DefaultQuestTablePaths[] =
	{
		TEXT("/Game/Blueprints/Data/QuestData.QuestData"),
		TEXT("/Game/Blueprints/Quests/DT_Quests.DT_Quests")
	};
}

UPLGYQuestSubsystem* UPLGYQuestSubsystem::Get(const UObject* WorldContextObject)
{
	if (!GEngine || !WorldContextObject)
	{
		return nullptr;
	}

	if (const UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull))
	{
		if (UGameInstance* GameInstance = World->GetGameInstance())
		{
			return GameInstance->GetSubsystem<UPLGYQuestSubsystem>();
		}
	}

	return nullptr;
}

void UPLGYQuestSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	QuestTable = nullptr;
	for (const TCHAR* Path : DefaultQuestTablePaths)
	{
		QuestTable = LoadObject<UDataTable>(nullptr, Path);
		if (QuestTable)
		{
			break;
		}
	}

	if (!QuestTable)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("UPLGYQuestSubsystem: 未找到任务表（已尝试 %s 等路径）。请创建任务表（行结构 FQuestData），或在蓝图里调用 SetQuestTable 指定。"),
			DefaultQuestTablePaths[0]);
		return;
	}

	RebuildFromTable();
}

void UPLGYQuestSubsystem::Deinitialize()
{
	RuntimeQuests.Empty();
	QuestTable = nullptr;

	Super::Deinitialize();
}

void UPLGYQuestSubsystem::SetQuestTable(UDataTable* InQuestTable)
{
	if (!InQuestTable || InQuestTable == QuestTable)
	{
		return;
	}

	QuestTable = InQuestTable;
	RebuildFromTable();
}

void UPLGYQuestSubsystem::RebuildFromTable()
{
	RuntimeQuests.Empty();

	if (!QuestTable)
	{
		return;
	}

	const TArray<FName> RowNames = QuestTable->GetRowNames();
	for (const FName& RowName : RowNames)
	{
		const FQuestData* RowData = QuestTable->FindRow<FQuestData>(RowName, TEXT("PLGYQuestSubsystem"));
		if (!RowData)
		{
			continue;
		}

		FQuestRuntime& Runtime = RuntimeQuests.Add(RowName);
		Runtime.Data = *RowData;
		Runtime.State = EQuestState::Inactive;
		Runtime.Progress = 0;
	}

	if (RuntimeQuests.Num() == 0)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("UPLGYQuestSubsystem: 任务表 %s 里没有可用行（检查行结构是否为 FQuestData）。"),
			*QuestTable->GetName());
		return;
	}

	TArray<FString> LoadedIDs;
	for (const TPair<FName, FQuestRuntime>& Pair : RuntimeQuests)
	{
		LoadedIDs.Add(Pair.Key.ToString());
	}

	UE_LOG(LogTemp, Log, TEXT("UPLGYQuestSubsystem: 已加载 %d 个任务定义（%s）：%s"),
		RuntimeQuests.Num(), *QuestTable->GetName(), *FString::Join(LoadedIDs, TEXT(", ")));
}

bool UPLGYQuestSubsystem::StartQuest(FName QuestID)
{
	FQuestRuntime* Runtime = RuntimeQuests.Find(QuestID);
	if (!Runtime)
	{
		UE_LOG(LogTemp, Warning, TEXT("UPLGYQuestSubsystem: 任务 %s 不存在（检查任务表行名）。"), *QuestID.ToString());
		return false;
	}

	if (Runtime->State == EQuestState::Completed)
	{
		return false;
	}

	if (Runtime->State == EQuestState::Active)
	{
		return true;
	}

	Runtime->State = EQuestState::Active;
	Runtime->Progress = 0;

	UE_LOG(LogTemp, Log, TEXT("UPLGYQuestSubsystem: 开始任务 %s（目标=%s，需要=%d）。"),
		*QuestID.ToString(), *Runtime->Data.TargetID.ToString(), Runtime->Data.RequiredCount);

	OnQuestProgressUpdated.Broadcast(QuestID, Runtime->Progress, Runtime->Data.RequiredCount);
	return true;
}

bool UPLGYQuestSubsystem::IsQuestActive(FName QuestID) const
{
	const FQuestRuntime* Runtime = RuntimeQuests.Find(QuestID);
	return Runtime && Runtime->State == EQuestState::Active;
}

bool UPLGYQuestSubsystem::IsQuestCompleted(FName QuestID) const
{
	const FQuestRuntime* Runtime = RuntimeQuests.Find(QuestID);
	return Runtime && Runtime->State == EQuestState::Completed;
}

EQuestState UPLGYQuestSubsystem::GetQuestState(FName QuestID) const
{
	const FQuestRuntime* Runtime = RuntimeQuests.Find(QuestID);
	return Runtime ? Runtime->State : EQuestState::Inactive;
}

int32 UPLGYQuestSubsystem::GetQuestProgress(FName QuestID) const
{
	const FQuestRuntime* Runtime = RuntimeQuests.Find(QuestID);
	return Runtime ? Runtime->Progress : 0;
}

int32 UPLGYQuestSubsystem::GetQuestRequiredCount(FName QuestID) const
{
	const FQuestRuntime* Runtime = RuntimeQuests.Find(QuestID);
	return Runtime ? Runtime->Data.RequiredCount : 0;
}

bool UPLGYQuestSubsystem::GetQuestData(FName QuestID, FQuestData& OutData) const
{
	const FQuestRuntime* Runtime = RuntimeQuests.Find(QuestID);
	if (!Runtime)
	{
		return false;
	}

	OutData = Runtime->Data;
	return true;
}

TArray<FName> UPLGYQuestSubsystem::GetActiveQuestIDs() const
{
	TArray<FName> Result;
	for (const TPair<FName, FQuestRuntime>& Pair : RuntimeQuests)
	{
		if (Pair.Value.State == EQuestState::Active)
		{
			Result.Add(Pair.Key);
		}
	}
	return Result;
}

void UPLGYQuestSubsystem::ResetAllQuests()
{
	for (TPair<FName, FQuestRuntime>& Pair : RuntimeQuests)
	{
		Pair.Value.State = EQuestState::Inactive;
		Pair.Value.Progress = 0;
	}

	UE_LOG(LogTemp, Log, TEXT("UPLGYQuestSubsystem: 已重置所有任务。"));
	OnQuestsReset.Broadcast();
}

void UPLGYQuestSubsystem::NotifyDialogueFinished(FName NPCID)
{
	if (NPCID.IsNone())
	{
		return;
	}

	AddProgress(EQuestType::Dialogue, NPCID, 1);
}

void UPLGYQuestSubsystem::NotifyEnemyKilled(FName EnemyID)
{
	if (EnemyID.IsNone())
	{
		return;
	}

	AddProgress(EQuestType::Kill, EnemyID, 1);
}

void UPLGYQuestSubsystem::NotifyItemCollected(FName ItemID, int32 Amount)
{
	if (ItemID.IsNone() || Amount <= 0)
	{
		return;
	}

	AddProgress(EQuestType::Collect, ItemID, Amount);
}

void UPLGYQuestSubsystem::AddProgress(EQuestType Type, FName TargetID, int32 Amount)
{
	if (Amount <= 0)
	{
		return;
	}

	for (TPair<FName, FQuestRuntime>& Pair : RuntimeQuests)
	{
		FQuestRuntime& Runtime = Pair.Value;
		if (Runtime.State != EQuestState::Active || Runtime.Data.QuestType != Type || Runtime.Data.TargetID != TargetID)
		{
			continue;
		}

		const FName QuestID = Pair.Key;
		Runtime.Progress = FMath::Clamp(Runtime.Progress + Amount, 0, Runtime.Data.RequiredCount);

		UE_LOG(LogTemp, Log, TEXT("UPLGYQuestSubsystem: 任务 %s 进度 %d/%d"),
			*QuestID.ToString(), Runtime.Progress, Runtime.Data.RequiredCount);

		OnQuestProgressUpdated.Broadcast(QuestID, Runtime.Progress, Runtime.Data.RequiredCount);

		if (Runtime.Progress >= Runtime.Data.RequiredCount)
		{
			MarkCompleted(QuestID);
		}
	}
}

void UPLGYQuestSubsystem::MarkCompleted(FName QuestID)
{
	FQuestRuntime* Runtime = RuntimeQuests.Find(QuestID);
	if (!Runtime || Runtime->State == EQuestState::Completed)
	{
		return;
	}

	Runtime->State = EQuestState::Completed;
	Runtime->Progress = Runtime->Data.RequiredCount;

	UE_LOG(LogTemp, Log, TEXT("UPLGYQuestSubsystem: 任务 %s 完成。"), *QuestID.ToString());

	OnQuestCompleted.Broadcast(QuestID);
}
