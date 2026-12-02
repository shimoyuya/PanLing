// Fill out your copyright notice in the Description page of Project Settings.


#include "Components/InventoryComponent.h"
#include "Subsystems/PLGYQuestSubsystem.h"

UInventoryComponent::UInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	MaxSlots = 60;
}

void UInventoryComponent::BeginPlay()
{
	Super::BeginPlay();
	InventorySlots.SetNum(MaxSlots);
	for (int32 i = 0; i < MaxSlots; i++)
	{
		InventorySlots[i].Clear();
	}
}

bool UInventoryComponent::AddItem(FName ItemID, int32 Amount)
{
	FItemData* ItemRow = nullptr;
	if (ItemDataTable)
	{
		ItemRow = ItemDataTable->FindRow<FItemData>(ItemID, TEXT("Add Item for Inventory"));
	}
	if (!ItemRow) return false;

    int32 Remaining = Amount;
    const int32 MaxStack = ItemRow->bIsStackable ? ItemRow->MaxStackSize : 1;

    for (FInventorySlot& Slot : InventorySlots)
    {
        if (!Slot.IsEmpty() && Slot.ItemID == ItemID && Slot.Quantity < MaxStack)
        {
            int32 CanAdd = FMath::Min(Remaining, MaxStack - Slot.Quantity);
            Slot.Quantity += CanAdd;
            Remaining -= CanAdd;
            if (Remaining == 0) break;
        }
    }

    while (Remaining > 0)
    {
        int32 EmptyIndex = FindEmptySlot();
        if (EmptyIndex == -1) break;

        FInventorySlot& EmptySlot = InventorySlots[EmptyIndex];
        int32 AddToSlot = FMath::Min(Remaining, MaxStack);
        EmptySlot.ItemID = ItemID;
        EmptySlot.Quantity = AddToSlot;
        Remaining -= AddToSlot;
    }

    OnInventoryUpdate.Broadcast(this);

    // 任务系统：收集任务按实际进入背包的数量上报
    const int32 AddedAmount = Amount - Remaining;
    if (AddedAmount > 0)
    {
        if (UPLGYQuestSubsystem* QuestSubsystem = UPLGYQuestSubsystem::Get(this))
        {
            QuestSubsystem->NotifyItemCollected(ItemID, AddedAmount);
        }
    }

    if (Remaining == 0) return true;
    return false;
}

void UInventoryComponent::RemoveItem(FName ItemID, int32 Amount)
{
    if (Amount <= 0 || ItemID.IsNone())
    {
        return;
    }

    int32 Remaining = Amount;

    for (FInventorySlot& Slot : InventorySlots)
    {
        if (Slot.IsEmpty() || Slot.ItemID != ItemID)
        {
            continue;
        }

        if (Slot.Quantity >= Remaining)
        {
            Slot.Quantity -= Remaining;
            if (Slot.Quantity == 0)
            {
                Slot.Clear();
            }
            Remaining = 0;
            break;
        }
        else
        {
            Remaining -= Slot.Quantity;
            Slot.Clear();
        }
    }

    OnInventoryUpdate.Broadcast(this);
}

int32 UInventoryComponent::FindEmptySlot()
{
    for (int32 i = 0; i < InventorySlots.Num(); ++i)
    {
        if (InventorySlots[i].IsEmpty()) return i;
    }
    return -1;
}

void UInventoryComponent::NotifyEquippedWeaponChanged()
{
    OnEquippedWeaponChanged.Broadcast();
}

bool UInventoryComponent::RemoveItemFromSlot(int32 SlotIndex, int32 Amount)
{
    if (!InventorySlots.IsValidIndex(SlotIndex) || Amount <= 0)
    {
        return false;
    }

    FInventorySlot& Slot = InventorySlots[SlotIndex];
    if (Slot.IsEmpty())
    {
        return false;
    }

    Slot.Quantity -= Amount;
    if (Slot.Quantity <= 0)
    {
        Slot.Clear();
    }

    OnInventoryUpdate.Broadcast(this);
    return true;
}

bool UInventoryComponent::ReplaceItemAtSlot(int32 SlotIndex, FName ItemID, int32 Quantity)
{
    if (!InventorySlots.IsValidIndex(SlotIndex) || ItemID.IsNone() || Quantity <= 0)
    {
        return false;
    }

    InventorySlots[SlotIndex].ItemID = ItemID;
    InventorySlots[SlotIndex].Quantity = Quantity;

    OnInventoryUpdate.Broadcast(this);
    return true;
}
