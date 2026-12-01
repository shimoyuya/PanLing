// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Items/ItemData.h"
#include "InventorySlotWidget.generated.h"

class UImage;
class UTextBlock;

/**
 * 
 */
UCLASS()
class PANLING_API UInventorySlotWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	void UpdateSlot(const FInventorySlot& SlotInfo, const FItemData* ItemData);
	void SetSlotIndex(int32 Index) { SlotIndex = Index; }
	void SetParentInventoryWidget(class UInventoryWidget* Parent) { ParentInventoryWidget = Parent; }

protected:
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
private:
	void SetSlotItemType(EItemType ItemType) { SlotItemType = ItemType; }

	UPROPERTY(meta = (BindWidget))
	UImage* ItemIcon;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* Quantity;

	int32 SlotIndex = -1;
	EItemType SlotItemType = EItemType::EIT_Common;

	UPROPERTY()
	class UInventoryWidget* ParentInventoryWidget = nullptr;
};