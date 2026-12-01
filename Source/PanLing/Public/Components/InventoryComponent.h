// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Items/ItemData.h"
#include "InventoryComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInventoryUpdate, UInventoryComponent*, InventoryComp);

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

	UFUNCTION(BlueprintCallable)
	TArray<FInventorySlot> GetInventorySlots() const { return InventorySlots; }

	FORCEINLINE UDataTable* GetItemDataTable() const { return ItemDataTable; }
};
