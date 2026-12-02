// Fill out your copyright notice in the Description page of Project Settings.


#include "HUD/DialogueWidget.h"
#include "Components/TextBlock.h"
#include "Characters/PanLingCharacter.h"
#include "HUD/PanLingHUD.h"
#include "NPC/BaseNPC.h"
#include "NPC/DialogueData.h"

void UDialogueWidget::UpdateDialogueText(const FText& SpeakerName, const FText& DialogueText)
{
    if (SpeakerNameText)
    {
        SpeakerNameText->SetText(SpeakerName);
    }
    if (DialogueContentText)
    {
        DialogueContentText->SetText(DialogueText);
    }
}

bool UDialogueWidget::StartDialogue(ABaseNPC* NPC)
{
    if (!NPC) return false;

    CurrentNPC = NPC;
    CurrentDataTable = NPC->GetDialogueDataTable();
    CurrentDialogueID = NPC->GetStartDialogueID();
    PendingNewStartID = NAME_None;

    if (!CurrentDataTable || CurrentDialogueID.IsNone())
    {
        // 没有可用的对话数据：保持隐藏并清理状态，避免显示一个空对话框
        EndDialogue();
        return false;
    }

    // 先取第一行文本，成功后再显示，避免出现空对话框
    if (!ContinueDialogue())
    {
        EndDialogue();
        return false;
    }

    SetVisibility(ESlateVisibility::Visible);
    return true;
}

bool UDialogueWidget::ContinueDialogue()
{
    // 对话链最后一行会把 CurrentDialogueID 设为 None，此时直接返回 false，
    // 不要用 None 去 FindRow（会刷 “requested invalid row 'None'” 的警告）
    if (!CurrentDataTable || CurrentDialogueID.IsNone())
    {
        return false;
    }

    FDialogueDate* Data = CurrentDataTable->FindRow<FDialogueDate>(CurrentDialogueID, TEXT("Dialogue"));
    if (Data)
    {
        UpdateDialogueText(Data->SpeakerName, Data->DialogueText);
        PendingNewStartID = Data->NewStartDialogueID;
        CurrentDialogueID = Data->NextRowName;
        return true;
    }

    // 没有下一行时只返回 false，由角色的 EndDialogue 统一收尾（停蒙太奇、隐藏界面、恢复输入）
    return false;
}

void UDialogueWidget::EndDialogue()
{
    if (IsValid(CurrentNPC) && !PendingNewStartID.IsNone())
    {
        CurrentNPC->SetStartDialogueID(PendingNewStartID);
    }

    CurrentDialogueID = NAME_None;
    CurrentDataTable = nullptr;
    CurrentNPC = nullptr;
    PendingNewStartID = NAME_None;
    SetVisibility(ESlateVisibility::Hidden);
}

void UDialogueWidget::NativeConstruct()
{
    Super::NativeConstruct();

    if (APlayerController* PC = GetOwningPlayer())
    {
        PlayerCharacter = Cast<APanLingCharacter>(PC->GetPawn());
    }
}

FReply UDialogueWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
    if(InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
    {
        // 控件可能先于 Pawn 创建，这里补一次懒取
        if (!PlayerCharacter)
        {
            if (APlayerController* PC = GetOwningPlayer())
            {
                PlayerCharacter = Cast<APanLingCharacter>(PC->GetPawn());
            }
        }

        if (PlayerCharacter)
        {
            if (PlayerCharacter->IsDialogueActive())
            {
                PlayerCharacter->AdvanceDialogue();
                return FReply::Handled();
            }

            // 角色已不在对话状态但界面仍可见：自行关闭，避免留下点不掉的对话框
            if (GetVisibility() == ESlateVisibility::Visible)
            {
                EndDialogue();
                return FReply::Handled();
            }
        }
    }
    return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}