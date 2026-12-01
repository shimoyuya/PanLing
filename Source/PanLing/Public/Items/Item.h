// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Items/ItemData.h"
#include "Interfaces/PickupInterface.h"
#include "Items/ItemTypes.h"
#include "Item.generated.h"

class USphereComponent;
class UWidgetComponent;

UCLASS()
class PANLING_API AItem : public AActor
{
	GENERATED_BODY()
	
public:
	AItem();

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	virtual void SphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	virtual void SphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	UStaticMeshComponent* ItemMesh;

	UPROPERTY(VisibleAnywhere)
	USphereComponent* Sphere;

	UPROPERTY(EditDefaultsOnly, Category = "Item Properties")
	FName ItemID;

	UPROPERTY(EditAnywhere, Category = "Item Properties")
	int32 ItemQuantity = 1;

private:
	void ShowPickupWidget();
	void HidePickupWidget();

	UPROPERTY(VisibleAnywhere)
	UWidgetComponent* PickupedWidget;

	UPROPERTY(EditDefaultsOnly, Category = "Item Properties")
	EItemType ItemType = EItemType::EIT_Common;
public:
	FName GetItemID() { return ItemID; }
	int32 GetItemQuantity() { return ItemQuantity; }
	FORCEINLINE EItemType GetItemType() const { return ItemType; }
	FORCEINLINE void SetItemID(FName NewID) { ItemID = NewID; }
	FORCEINLINE void SetItemQuantity(int32 NewQuantity) { ItemQuantity = NewQuantity; }
};