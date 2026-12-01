// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Items/ItemTypes.h"
#include "ContextMenu.generated.h"

class UButton;
class UInventoryWidget;

/**
 * 
 */
UCLASS()
class PANLING_API UContextMenu : public UUserWidget
{
	GENERATED_BODY()
	
public:
	void Init(int32 InSlotIndex, UInventoryWidget* InInventoryWidget, EItemType InSlotItemType);

protected:
	virtual void NativeConstruct() override;

private:
	void SetOverlayVisibility(UButton* Button, bool bShow);

	UPROPERTY(meta = (BindWidget))
	UButton* Equip;

	UPROPERTY(meta = (BindWidget))
	UButton* Use;

	UPROPERTY(meta = (BindWidget))
	UButton* Discard;

	UFUNCTION()
	void OnEquipWeaponClicked();

	UFUNCTION()
	void OnUseItemClicked();

	UFUNCTION()
	void OnDiscardItemClicked();

	int32 SlotIndex;

	UPROPERTY()
	UInventoryWidget* InventoryWidget;

	EItemType SlotItemType = EItemType::EIT_Common;
};
