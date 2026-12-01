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

void UDialogueWidget::StartDialogue(ABaseNPC* NPC)
{
    if (!NPC) return;

    CurrentNPC = NPC;
    CurrentDataTable = NPC->GetDialogueDataTable();
    CurrentDialogueID = NPC->GetStartDialogueID();
    PendingNewStartID = NAME_None;

    if (CurrentDataTable && !CurrentDialogueID.IsNone())
    {
        ContinueDialogue();
        SetVisibility(ESlateVisibility::Visible);
    }
}

bool UDialogueWidget::ContinueDialogue()
{
    if (!CurrentDataTable)  return false;

    FDialogueDate* Data = CurrentDataTable->FindRow<FDialogueDate>(CurrentDialogueID, TEXT("Dialogue"));
    if (Data)
    {
        UpdateDialogueText(Data->SpeakerName, Data->DialogueText);
        PendingNewStartID = Data->NewStartDialogueID;
        CurrentDialogueID = Data->NextRowName;
        return true;
    }
    else
    {
        EndDialogue();
        return false;
    }
}

void UDialogueWidget::EndDialogue()
{
    if (CurrentNPC && !PendingNewStartID.IsNone())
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
        if (PlayerCharacter && PlayerCharacter->IsDialogueActive())
        {
            PlayerCharacter->AdvanceDialogue();
            return FReply::Handled();
        }
    }
    return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}