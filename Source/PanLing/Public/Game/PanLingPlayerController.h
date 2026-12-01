// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputActionValue.h"
#include "PanLingPlayerController.generated.h"

class APanLingCharacter;
class UInputMappingContext;
class UInputAction;
class UInventoryWidget;

/**
 * 
 */
UCLASS()
class PANLING_API APanLingPlayerController : public APlayerController
{
	GENERATED_BODY()
public:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

	/** 背包打开时世界处于暂停，Enhanced Input 不再派发动作，关闭背包的按键在这里单独接收 */
	virtual bool InputKey(const FInputKeyParams& Params) override;

protected:
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void Jump();
	void StopJumping();
	void EKeyPressed();
	void Attack();
	void Dodge();
	void Lock();
	void FkeyPressed();
	void Inventory();

private:
	void OpenInventory();
	void CloseInventory();
	UInventoryWidget* GetInventoryWidget();

	UPROPERTY()
	UInventoryWidget* InventoryWidget = nullptr;

	bool bInventoryOpen = false;

	UPROPERTY(EditAnywhere, Category = "Inputs")
	UInputMappingContext* PanLingContext;

	UPROPERTY(EditAnywhere, Category = "Inputs")
	UInputAction* MoveAction;

	UPROPERTY(EditAnywhere, Category = "Inputs")
	UInputAction* LookAction;

	UPROPERTY(EditAnywhere, Category = "Inputs")
	UInputAction* JumpAction;

	UPROPERTY(EditAnywhere, Category = "Inputs")
	UInputAction* EkeyAction;

	UPROPERTY(EditAnywhere, Category = "Inputs")
	UInputAction* AttackAction;

	UPROPERTY(EditAnywhere, Category = "Inputs")
	UInputAction* DodgeAction;

	UPROPERTY(EditAnywhere, Category = "Inputs")
	UInputAction* LockAction;

	UPROPERTY(EditAnywhere, Category = "Inputs")
	UInputAction* FkeyAction;

	UPROPERTY(EditAnywhere, Category = "Inputs")
	UInputAction* InventorAction;

	UPROPERTY()
	APanLingCharacter* PanLingCharacter;
};
