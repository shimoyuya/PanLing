// Fill out your copyright notice in the Description page of Project Settings.


#include "HUD/InventoryWidget.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "HUD/InventorySlotWidget.h"
#include "Components/InventoryComponent.h"
#include "Components/AttributeComponent.h"
#include "Characters/PanLingCharacter.h"
#include "HUD/ContextMenu.h"
#include "Items/Weapons/Weapon.h"
#include "Blueprint/SlateBlueprintLibrary.h"

void UInventoryWidget::InitializeInventorySlots()
{
    if (!InventorySlots || !SlotWidgetClass) return;

    PC = GetOwningPlayer();
    if (!PC) return;

    InventorySlots->ClearChildren();
    CachedSlotWidgets.Empty();

    for (int32 Row = 0; Row < RowCount; ++Row)
    {
        for (int32 Col = 0; Col < ColumnCount; ++Col)
        {
            UInventorySlotWidget* NewSlot = CreateWidget<UInventorySlotWidget>(PC, SlotWidgetClass);
            if (NewSlot)
            {
                NewSlot->SetParentInventoryWidget(this);
                NewSlot->SetSlotIndex(CachedSlotWidgets.Num());

                UUniformGridSlot* GridSlot = InventorySlots->AddChildToUniformGrid(NewSlot);
                if (GridSlot)
                {
                    GridSlot->SetRow(Row);
                    GridSlot->SetColumn(Col);
                }
                FInventorySlot EmptySlot;
                NewSlot->UpdateSlot(EmptySlot, nullptr);
                CachedSlotWidgets.Add(NewSlot);
            }
        }
    }
}

void UInventoryWidget::RefreshEquippedWeaponUI()
{
    if (!EquippedWeaponSlot)
    {
        return;
    }

    // 控件可能先于 Pawn 被创建，这里补一次懒取
    if (!CachedCharacter)
    {
        if (APlayerController* OwningPC = GetOwningPlayer())
        {
            CachedCharacter = Cast<APanLingCharacter>(OwningPC->GetPawn());
            if (CachedCharacter && !CachedInventoryComp)
            {
                CachedInventoryComp = CachedCharacter->FindComponentByClass<UInventoryComponent>();
            }
        }
    }

    AWeapon* EquippedWeapon = CachedCharacter ? CachedCharacter->GetEquippedWeapon() : nullptr;

    FInventorySlot SlotInfo;
    const FItemData* ItemData = nullptr;

    if (EquippedWeapon && !EquippedWeapon->GetItemID().IsNone())
    {
        SlotInfo.ItemID = EquippedWeapon->GetItemID();
        SlotInfo.Quantity = 1;

        if (CachedInventoryComp)
        {
            if (UDataTable* DataTable = CachedInventoryComp->GetItemDataTable())
            {
                ItemData = DataTable->FindRow<FItemData>(SlotInfo.ItemID, TEXT("EquippedWeaponUI"));
            }
        }
    }

    EquippedWeaponSlot->UpdateSlot(SlotInfo, ItemData);
}

void UInventoryWidget::RefreshInventoryUI(UInventoryComponent* InventoryComp)
{
    if (!InventoryComp) return;

    const TArray<FInventorySlot>& SlotsData = InventoryComp->GetInventorySlots();
    UDataTable* ItemDataTable = InventoryComp->GetItemDataTable();

    for (int32 i = 0; i < CachedSlotWidgets.Num(); ++i)
    {
        if (i < SlotsData.Num())
        {
            const FInventorySlot& SlotInfo = SlotsData[i];
            const FItemData* ItemData = nullptr;

            if (!SlotInfo.IsEmpty() && ItemDataTable)
            {
                ItemData = ItemDataTable->FindRow<FItemData>(SlotInfo.ItemID, TEXT("InventoryUI Update"));
            }

            CachedSlotWidgets[i]->UpdateSlot(SlotInfo, ItemData);
        }
    }
}

void UInventoryWidget::ShowContextMenuForSlot(int32 SlotIndex, FVector2D ScreenPosition, EItemType SlotType)
{
    CloseContextMenu();

    if (!CachedInventoryComp) return;
    const TArray<FInventorySlot>& Slots = CachedInventoryComp->GetInventorySlots();
    if (!Slots.IsValidIndex(SlotIndex) || Slots[SlotIndex].IsEmpty()) return;

    if (ContextMenuClass && PC)
    {
        CurrentContextMenu = CreateWidget<UContextMenu>(PC, ContextMenuClass);
        if (CurrentContextMenu)
        {
            CurrentContextMenu->Init(SlotIndex, this, SlotType);

            FVector2D PixelPosition;
            FVector2D ViewportPosition;
            USlateBlueprintLibrary::AbsoluteToViewport(this, ScreenPosition, PixelPosition, ViewportPosition);
            CurrentContextMenu->SetPositionInViewport(ViewportPosition, false);

            CurrentContextMenu->AddToViewport();
        }
    }

}

void UInventoryWidget::EquipItem(int32 SlotIndex)
{
    if (!CachedCharacter || !CachedInventoryComp) return;

    FItemData ItemData;
    if (!CanEquipItem(SlotIndex, ItemData)) return;

    const TArray<FInventorySlot>& Slots = CachedInventoryComp->GetInventorySlots();
    if (!Slots.IsValidIndex(SlotIndex)) return;

    // 先拷贝一份：换装过程中该格子会被改写
    const FInventorySlot EquipSlot = Slots[SlotIndex];

    // 先把新武器生成出来，失败时背包与角色状态都保持原样
    UWorld* World = GetWorld();
    AWeapon* NewWeapon = (World && ItemData.ItemClass) ? World->SpawnActor<AWeapon>(ItemData.ItemClass) : nullptr;
    if (!NewWeapon)
    {
        return;
    }
    NewWeapon->SetItemID(ItemData.ItemID);

    AWeapon* OldWeapon = CachedCharacter->GetEquippedWeapon();
    if (OldWeapon)
    {
        // 旧武器直接占回“被换下的那一格”，位置固定、不会复制或丢失
        bool bSwapped = false;
        if (EquipSlot.Quantity <= 1)
        {
            bSwapped = CachedInventoryComp->ReplaceItemAtSlot(SlotIndex, OldWeapon->GetItemID(), 1);
        }
        else if (CachedInventoryComp->AddItem(OldWeapon->GetItemID(), 1))
        {
            // 理论上武器不会堆叠；真遇到堆叠时先放回空位，再从指定格扣一个
            bSwapped = CachedInventoryComp->RemoveItemFromSlot(SlotIndex, 1);
        }

        if (!bSwapped)
        {
            NewWeapon->Destroy();
            if (GEngine)
            {
                GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, TEXT("包已满，无法装备新武器"));
            }
            return;
        }

        OldWeapon->Destroy();
        CachedCharacter->SetEquippedWeapon(nullptr);
    }
    else if (!CachedInventoryComp->RemoveItemFromSlot(SlotIndex, 1))
    {
        // 空手换装：直接消耗这一格
        NewWeapon->Destroy();
        return;
    }

    CachedCharacter->EquipWeapon(NewWeapon);
    RefreshInventoryUI(CachedInventoryComp);
    CloseContextMenu();
}

void UInventoryWidget::DiscardItem(int32 SlotIndex)
{
    if (!CachedCharacter || !CachedInventoryComp) return;

    const TArray<FInventorySlot>& Slots = CachedInventoryComp->GetInventorySlots();
    if (!Slots.IsValidIndex(SlotIndex)) return;

    const FInventorySlot ItemSlot = Slots[SlotIndex];
    if (ItemSlot.IsEmpty()) return;

    UDataTable* DataTable = CachedInventoryComp->GetItemDataTable();
    if (!DataTable) return;

    FItemData* ItemRow = DataTable->FindRow<FItemData>(ItemSlot.ItemID, TEXT("Discard"));
    if (!ItemRow) return;

    SpawnDroppedItem(*ItemRow, ItemSlot.Quantity);
    CachedInventoryComp->RemoveItemFromSlot(SlotIndex, ItemSlot.Quantity);
    RefreshInventoryUI(CachedInventoryComp);
    CloseContextMenu();
}

void UInventoryWidget::UseItem(int32 SlotIndex)
{
    if (!CachedCharacter || !CachedInventoryComp) return;

    const TArray<FInventorySlot>& Slots = CachedInventoryComp->GetInventorySlots();
    if (!Slots.IsValidIndex(SlotIndex)) return;

    const FInventorySlot& ItemSlot = Slots[SlotIndex];
    if (ItemSlot.IsEmpty()) return;

    UDataTable* DataTable = CachedInventoryComp->GetItemDataTable();
    if (!DataTable) return;

    FItemData* ItemRow = DataTable->FindRow<FItemData>(ItemSlot.ItemID, TEXT("UseItem"));
    if (!ItemRow) return;

    if (ItemRow->ItemType != EItemType::EIT_Consume) return;

    const float HealValue = ItemRow->Value;
    if (HealValue > 0.f)
    {
        UAttributeComponent* Attributes = CachedCharacter->GetAttributeComponent();
        if (Attributes)
        {
            Attributes->AddHealth(HealValue);
            CachedCharacter->SetHUDHealth();
        }
    }

    CachedInventoryComp->RemoveItemFromSlot(SlotIndex, 1);
    RefreshInventoryUI(CachedInventoryComp);
    CloseContextMenu();
}

void UInventoryWidget::CloseContextMenu()
{
    if (CurrentContextMenu)
    {
        CurrentContextMenu->RemoveFromParent();
        CurrentContextMenu = nullptr;
    }
}

void UInventoryWidget::NativeConstruct()
{
    Super::NativeConstruct();

    PC = GetOwningPlayer();
    if (!PC) return;

    CachedCharacter = Cast<APanLingCharacter>(PC->GetPawn());
    if (CachedCharacter)
    {
        CachedInventoryComp = CachedCharacter->FindComponentByClass<UInventoryComponent>();
    }
}

FReply UInventoryWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
    if (CurrentContextMenu)
    {
        CloseContextMenu();
        return FReply::Handled();
    }
    return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

bool UInventoryWidget::CanEquipItem(int32 SlotIndex, FItemData& OutItemData)
{
    if (!CachedInventoryComp) return false;

    const TArray<FInventorySlot>& Slots = CachedInventoryComp->GetInventorySlots();
    if (!Slots.IsValidIndex(SlotIndex) || Slots[SlotIndex].IsEmpty()) return false;

    const FInventorySlot& ItemSlot = Slots[SlotIndex];
    UDataTable* DataTable = CachedInventoryComp->GetItemDataTable();
    if (!DataTable) return false;

    FItemData* ItemRow = DataTable->FindRow<FItemData>(ItemSlot.ItemID, TEXT("Equip"));
    if (!ItemRow) return false;

    if (ItemRow->ItemType != EItemType::EIT_Weapon) return false;

    OutItemData = *ItemRow;
    return true;
}

void UInventoryWidget::SpawnDroppedItem(const FItemData& ItemData, int32 Quantity)
{
    if (!CachedCharacter || !ItemData.ItemClass) return;

    UWorld* World = GetWorld();
    if (!World) return;

    FVector SpawnLocation = CachedCharacter->GetActorLocation() + CachedCharacter->GetActorForwardVector() * 100.0f;
    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

    AItem* DroppedItem = World->SpawnActor<AItem>(ItemData.ItemClass, SpawnLocation, FRotator::ZeroRotator, SpawnParams);

    if (DroppedItem)
    {
        DroppedItem->SetItemID(ItemData.ItemID);
        DroppedItem->SetItemQuantity(Quantity);
    }
}
