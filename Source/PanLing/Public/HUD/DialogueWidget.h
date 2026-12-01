// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DialogueWidget.generated.h"

class UTextBlock;

/**
 * 
 */
UCLASS()
class PANLING_API UDialogueWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
    void UpdateDialogueText(const FText& SpeakerName, const FText& DialogueText);
    void StartDialogue(class ABaseNPC* NPC);
    bool ContinueDialogue();
    void EndDialogue();

protected:
    virtual void NativeConstruct() override;
    virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
    UPROPERTY(meta = (BindWidget))
    UTextBlock* SpeakerNameText;

    UPROPERTY(meta = (BindWidget))
    UTextBlock* DialogueContentText;

    UPROPERTY()
    class APanLingCharacter* PlayerCharacter;

    UPROPERTY()
    UDataTable* CurrentDataTable = nullptr;

    FName CurrentDialogueID;

    UPROPERTY()
    ABaseNPC* CurrentNPC = nullptr;

    FName PendingNewStartID;
};
