// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Items/ItemData.h"
#include "InventoryWidget.generated.h"

class UUniformGridPanel;
class UInventorySlotWidget;
class UInventoryComponent;
class UContextMenu;

UCLASS()
class PANLING_API UInventoryWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
    UFUNCTION(BlueprintCallable, Category = "Inventory")
    void InitializeInventorySlots();

    UFUNCTION()
    void RefreshInventoryUI(UInventoryComponent* InventoryComp);

    /** 刷新“已装备武器”独立槽位（由背包组件的 OnEquippedWeaponChanged 驱动） */
    UFUNCTION()
    void RefreshEquippedWeaponUI();

    void ShowContextMenuForSlot(int32 SlotIndex, FVector2D ScreenPosition, EItemType SlotType);
    void EquipItem(int32 SlotIndex);
    void DiscardItem(int32 SlotIndex);
    void UseItem(int32 SlotIndex);
    void CloseContextMenu();

protected:
    virtual void NativeConstruct() override;
    virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
    bool CanEquipItem(int32 SlotIndex, FItemData& OutItemData);
    void SpawnDroppedItem(const FItemData& ItemData, int32 Quantity);

    UPROPERTY(meta = (BindWidget))
    UUniformGridPanel* InventorySlots;

    /** 已装备武器槽位：WBP_Inventory 中放置名为 EquippedWeaponSlot 的 WBP_InventorySlot，位置与大小全由蓝图决定 */
    UPROPERTY(meta = (BindWidget))
    UInventorySlotWidget* EquippedWeaponSlot;

    UPROPERTY(EditAnywhere, Category = "Inventory")
    TSubclassOf<UInventorySlotWidget> SlotWidgetClass;

    UPROPERTY(EditAnywhere, Category = "Inventory")
    int32 RowCount = 6;

    UPROPERTY(EditAnywhere, Category = "Inventory")
    int32 ColumnCount = 10;

    UPROPERTY()
    TArray<UInventorySlotWidget*> CachedSlotWidgets;

    UPROPERTY(EditAnywhere, Category = "Inventory")
    TSubclassOf<UContextMenu> ContextMenuClass;

    UPROPERTY()
    UContextMenu* CurrentContextMenu = nullptr;

    UPROPERTY()
    class APanLingCharacter* CachedCharacter = nullptr;

    UPROPERTY()
    class UInventoryComponent* CachedInventoryComp = nullptr;

    UPROPERTY()
    class APlayerController* PC;

public:
    FORCEINLINE UInventoryComponent* GetInventoryComp() const { return CachedInventoryComp; }
    FORCEINLINE APanLingCharacter* GetCharacter() const { return CachedCharacter; }
};
