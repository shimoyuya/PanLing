// Fill out your copyright notice in the Description page of Project Settings.


#include "HUD/QuestWidget.h"
#include "Components/TextBlock.h"
#include "Quests/QuestTypes.h"
#include "Subsystems/PLGYQuestSubsystem.h"

void UQuestWidget::NativeConstruct()
{
	Super::NativeConstruct();

	QuestSubsystem = UPLGYQuestSubsystem::Get(this);
	if (QuestSubsystem)
	{
		QuestSubsystem->OnQuestProgressUpdated.AddDynamic(this, &UQuestWidget::HandleQuestProgressUpdated);
		QuestSubsystem->OnQuestCompleted.AddDynamic(this, &UQuestWidget::HandleQuestCompleted);
		QuestSubsystem->OnQuestsReset.AddDynamic(this, &UQuestWidget::HandleQuestsReset);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("UQuestWidget: 未找到 UPLGYQuestSubsystem，任务栏不会更新。"));
	}

	RefreshQuestList();
}

void UQuestWidget::NativeDestruct()
{
	if (QuestSubsystem)
	{
		QuestSubsystem->OnQuestProgressUpdated.RemoveDynamic(this, &UQuestWidget::HandleQuestProgressUpdated);
		QuestSubsystem->OnQuestCompleted.RemoveDynamic(this, &UQuestWidget::HandleQuestCompleted);
		QuestSubsystem->OnQuestsReset.RemoveDynamic(this, &UQuestWidget::HandleQuestsReset);
	}

	QuestSubsystem = nullptr;

	Super::NativeDestruct();
}

void UQuestWidget::HandleQuestProgressUpdated(FName QuestID, int32 Progress, int32 RequiredCount)
{
	RefreshQuestList();
}

void UQuestWidget::HandleQuestCompleted(FName QuestID)
{
	RefreshQuestList();
}

void UQuestWidget::HandleQuestsReset()
{
	RefreshQuestList();
}

void UQuestWidget::RefreshQuestList()
{
	if (!QuestSubsystem)
	{
		QuestSubsystem = UPLGYQuestSubsystem::Get(this);
	}

	if (!QuestListText)
	{
		if (!bWarnedMissingText)
		{
			bWarnedMissingText = true;
			UE_LOG(LogTemp, Warning, TEXT("UQuestWidget: 未绑定 QuestListText（在 WBP 里放一个同名 TextBlock 即可）。"));
		}
		return;
	}

	FString QuestList;
	if (QuestSubsystem)
	{
		const TArray<FName> ActiveQuestIDs = QuestSubsystem->GetActiveQuestIDs();
		for (const FName& QuestID : ActiveQuestIDs)
		{
			FQuestData Data;
			if (!QuestSubsystem->GetQuestData(QuestID, Data))
			{
				continue;
			}

			if (!QuestList.IsEmpty())
			{
				QuestList += TEXT("\n");
			}

			QuestList += FString::Printf(TEXT("%s  %d/%d"),
				*Data.QuestName.ToString(),
				QuestSubsystem->GetQuestProgress(QuestID),
				Data.RequiredCount);
		}
	}

	QuestListText->SetText(FText::FromString(QuestList));
}
