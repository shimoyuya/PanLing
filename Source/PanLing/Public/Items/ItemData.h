#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Items/ItemTypes.h"
#include "ItemData.generated.h"

class AItem;

USTRUCT(BlueprintType)
struct FItemData : public FTableRowBase
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Item")
	FName ItemID;

	UPROPERTY(EditAnywhere, Category = "Item")
	FText ItemName;

	UPROPERTY(EditAnywhere, Category = "Item")
	TSubclassOf<AItem> ItemClass;

	UPROPERTY(EditAnywhere, Category = "Item")
	TSoftObjectPtr<UTexture2D> Icon;

	UPROPERTY(EditAnywhere, Category = "Item")
	bool bIsStackable;

	UPROPERTY(EditAnywhere, Category = "Item", meta = (EditCondition = "bIsStackable"))
	int32 MaxStackSize;

	UPROPERTY(EditAnywhere, Category = "Item")
	EItemType ItemType;

	UPROPERTY(EditAnywhere, Category = "Item", meta = (EditCondition = "IsConsume()", EditConditionHides))
	float Value;

	bool IsConsume() const { return ItemType == EItemType::EIT_Consume; }

	FItemData() : ItemID(NAME_None), ItemClass(nullptr), bIsStackable(false), MaxStackSize(1), ItemType(EItemType::EIT_Common), Value(0.f){}
};

USTRUCT(BlueprintType)
struct FInventorySlot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Inventory")
	FName ItemID;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory")
	int32 Quantity;

	FInventorySlot() : Quantity(0), ItemID(NAME_None) {}

	bool IsEmpty() const { return Quantity <= 0 || ItemID.IsNone(); }
	void Clear() { ItemID = NAME_None; Quantity = 0; }
};