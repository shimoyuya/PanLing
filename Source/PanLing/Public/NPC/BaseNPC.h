// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Characters/CharacterTypes.h"
#include "BaseNPC.generated.h"

class USphereComponent;
class UWidgetComponent;
class UAnimMontage;

UCLASS()
class PANLING_API ABaseNPC : public ACharacter
{
	GENERATED_BODY()

public:
	ABaseNPC();
	void PlayDialoguekMontage();
	void StopDialoguekMontage();

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	virtual void SphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
	
	UFUNCTION()
	virtual void SphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	UPROPERTY(VisibleAnywhere)
	USphereComponent* Sphere;

private:
	void SetWidgetVisibility(UWidgetComponent* Widget, bool Visibility);

	UPROPERTY(EditDefaultsOnly, Category = "Dialogue")
	UWidgetComponent* InteractWidget;

	UPROPERTY(EditAnywhere, Category = "Dialogue")
	class UDataTable* DialogueDataTable;

	UPROPERTY(EditAnywhere, Category = "Dialogue")
	FName StartDialogueID;

	UPROPERTY(EditDefaultsOnly, Category = "Dialogue")
	UAnimMontage* DialogueMontage;

	/** 任务系统使用的 NPC ID（与对话任务的 TargetID 对应） */
	UPROPERTY(EditAnywhere, Category = "Quest")
	FName NPCID;

	/** 对话结束后自动开始的任务 ID（可空） */
	UPROPERTY(EditAnywhere, Category = "Quest")
	FName StartQuestOnDialogueEnd;

public:
	FORCEINLINE class UDataTable* GetDialogueDataTable() const { return DialogueDataTable; }
	FORCEINLINE FName GetStartDialogueID() const { return StartDialogueID; }
	FORCEINLINE void SetStartDialogueID(FName NewID) { StartDialogueID = NewID; }
	FORCEINLINE FName GetNPCID() const { return NPCID; }
	FORCEINLINE FName GetStartQuestOnDialogueEnd() const { return StartQuestOnDialogueEnd; }
};
