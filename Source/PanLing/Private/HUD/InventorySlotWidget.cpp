// Fill out your copyright notice in the Description page of Project Settings.


#include "HUD/InventorySlotWidget.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Input/Reply.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "HUD/InventoryWidget.h"

void UInventorySlotWidget::UpdateSlot(const FInventorySlot& SlotInfo, const FItemData* ItemData)
{
	if (SlotInfo.IsEmpty() || ItemData == nullptr)
	{
		if (ItemIcon)
		{
			ItemIcon->SetVisibility(ESlateVisibility::Hidden);
			ItemIcon->SetBrushFromTexture(nullptr);
		}
		if (Quantity)
			Quantity->SetVisibility(ESlateVisibility::Hidden);
		return;
	}

	ItemIcon->SetVisibility(ESlateVisibility::Visible);
	if (ItemData->Icon.IsPending())
		ItemData->Icon.LoadSynchronous();
	if (ItemData->Icon.IsValid())
		ItemIcon->SetBrushFromTexture(ItemData->Icon.Get());

	if (Quantity)
	{
		if (SlotInfo.Quantity > 1)
		{
			Quantity->SetText(FText::AsNumber(SlotInfo.Quantity));
			Quantity->SetVisibility(ESlateVisibility::Visible);
		}
		else
		{
			Quantity->SetVisibility(ESlateVisibility::Hidden);
		}
	}
	SetSlotItemType(ItemData->ItemType);
}

FReply UInventorySlotWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		if (ParentInventoryWidget && SlotIndex != -1)
		{
			FVector2D MousePosition = InMouseEvent.GetScreenSpacePosition();
			ParentInventoryWidget->ShowContextMenuForSlot(SlotIndex, MousePosition, SlotItemType);
		}
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}
