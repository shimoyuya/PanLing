// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DialogueWidget.generated.h"

class UTextBlock;
class ABaseNPC;

/**
 * 
 */
UCLASS()
class PANLING_API UDialogueWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
    void UpdateDialogueText(const FText& SpeakerName, const FText& DialogueText);
    /** 开始对话；没有可用对话数据时返回 false，且不会显示界面 */
    bool StartDialogue(class ABaseNPC* NPC);
    bool ContinueDialogue();
    void EndDialogue();

    /** 当前正在对话的 NPC（可能已被销毁，使用前请 IsValid） */
    FORCEINLINE ABaseNPC* GetCurrentNPC() const { return CurrentNPC; }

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
