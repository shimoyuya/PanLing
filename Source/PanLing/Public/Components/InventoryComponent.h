// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Items/ItemData.h"
#include "InventoryComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInventoryUpdate, UInventoryComponent*, InventoryComp);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnEquippedWeaponChanged);

class AItem;
class UDataTable;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class PANLING_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UInventoryComponent();

	UPROPERTY()
	FOnInventoryUpdate OnInventoryUpdate;

	/** 角色装备/卸下/替换武器时广播，供 UI 刷新“已装备武器”槽位 */
	UPROPERTY(BlueprintAssignable, Category = "Item")
	FOnEquippedWeaponChanged OnEquippedWeaponChanged;

	/** 由角色在武器变化时调用 */
	void NotifyEquippedWeaponChanged();

protected:
	virtual void BeginPlay() override;

private:
	int32 FindEmptySlot();

	TArray<FInventorySlot> InventorySlots;

	UPROPERTY(EditAnywhere, Category = "Item")
	int32 MaxSlots;

	UPROPERTY(EditAnywhere, Category = "Item")
	UDataTable* ItemDataTable;

public:
	bool AddItem(FName ItemID, int32 Amount);
	void RemoveItem(FName ItemID, int32 Amount);

	/** 按槽位移除物品：同 ItemID 在多个格子时不会删错格（装备/使用/丢弃用） */
	bool RemoveItemFromSlot(int32 SlotIndex, int32 Amount);

	/** 用指定物品替换某个槽位的内容：换装时把旧武器放回被换下的那一格 */
	bool ReplaceItemAtSlot(int32 SlotIndex, FName ItemID, int32 Quantity);

	UFUNCTION(BlueprintCallable)
	TArray<FInventorySlot> GetInventorySlots() const { return InventorySlots; }

	FORCEINLINE UDataTable* GetItemDataTable() const { return ItemDataTable; }
};
