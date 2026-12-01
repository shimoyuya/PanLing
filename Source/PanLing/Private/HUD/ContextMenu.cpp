// Fill out your copyright notice in the Description page of Project Settings.


#include "HUD/ContextMenu.h"
#include "Components/Button.h"
#include "Components/Overlay.h"
#include "HUD/InventoryWidget.h"
#include "Components/InventoryComponent.h"

void UContextMenu::Init(int32 InSlotIndex, UInventoryWidget* InInventoryWidget, EItemType InSlotItemType)
{
	SlotIndex = InSlotIndex;
	InventoryWidget = InInventoryWidget;
	SlotItemType = InSlotItemType;
	
    bool bShowEquip = false;
    bool bShowUse = false;
    bool bShowDiscard = true;

    switch (SlotItemType)
    {
    case EItemType::EIT_Common:
        break;
    case EItemType::EIT_Weapon:
        bShowEquip = true;
        break;
    case EItemType::EIT_Consume:
        bShowUse = true;
        break;
    default:
        break;
    }

    SetOverlayVisibility(Equip, bShowEquip);
    SetOverlayVisibility(Use, bShowUse);
    SetOverlayVisibility(Discard, bShowDiscard);
}

void UContextMenu::NativeConstruct()
{
	Super::NativeConstruct();

	if (Equip) Equip->OnClicked.AddDynamic(this, &UContextMenu::OnEquipWeaponClicked);
	if (Use) Use->OnClicked.AddDynamic(this, &UContextMenu::OnUseItemClicked);
	if (Discard) Discard->OnClicked.AddDynamic(this, &UContextMenu::OnDiscardItemClicked);
}

void UContextMenu::SetOverlayVisibility(UButton* Button, bool bShow)
{
    if (Button)
    {
        if (UOverlay* Overlay = Cast<UOverlay>(Button->GetParent()))
        {
            Overlay->SetVisibility(bShow ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
        }
        else
        {
            Button->SetVisibility(bShow ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
        }
    }
}

void UContextMenu::OnEquipWeaponClicked()
{
	if (InventoryWidget)
	{
		InventoryWidget->EquipItem(SlotIndex);
	}
	RemoveFromParent();
}

void UContextMenu::OnUseItemClicked()
{
	if (InventoryWidget)
	{
		InventoryWidget->UseItem(SlotIndex);
	}
	RemoveFromParent();
}

void UContextMenu::OnDiscardItemClicked()
{
	if (InventoryWidget)
	{
		InventoryWidget->DiscardItem(SlotIndex);
	}
	RemoveFromParent();
}