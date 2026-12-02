// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputActionValue.h"
#include "Templates/SubclassOf.h"
#include "PanLingPlayerController.generated.h"

class APanLingCharacter;
class UInputMappingContext;
class UInputAction;
class UInventoryWidget;
class UUserWidget;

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
	virtual void OnPossess(APawn* InPawn) override;

	/** 背包打开时世界处于暂停，Enhanced Input 不再派发动作，关闭背包的按键在这里单独接收 */
	virtual bool InputKey(const FInputKeyParams& Params) override;

	/** 玩家死亡：关闭 UI、锁定输入、显示死亡界面 */
	void HandlePlayerDeath();

	/** 死亡界面按钮调用：原地重生（回满属性、恢复碰撞/状态、传送回 PlayerStart），不重载关卡 */
	UFUNCTION(BlueprintCallable, Category = "Death")
	void RespawnPlayer();

	/** 立即重开当前关卡（死亡界面上的按钮也可以调用） */
	UFUNCTION(BlueprintCallable, Category = "Death")
	void RestartLevelAfterDeath();

	/** 关卡开始时按 GameFlow 请求显示开始菜单 */
	void TryShowStartMenuAtLevelStart();

	/** 开始菜单：开始游戏（重置任务并进入游戏） */
	UFUNCTION(BlueprintCallable, Category = "Menu")
	void StartGameFromStartMenu();

	/** 开始菜单：继续游戏（暂无存档系统，直接恢复当前关卡） */
	UFUNCTION(BlueprintCallable, Category = "Menu")
	void ContinueGameFromStartMenu();

	/** 暂停菜单：继续游戏 */
	UFUNCTION(BlueprintCallable, Category = "Menu")
	void ResumeGameFromPauseMenu();

	/** 暂停菜单：返回开始游戏界面（重载关卡并在关卡开始时显示开始菜单） */
	UFUNCTION(BlueprintCallable, Category = "Menu")
	void ReturnToStartMenu();

	/** 菜单：退出游戏 */
	UFUNCTION(BlueprintCallable, Category = "Menu")
	void QuitGameFromMenu();

	FORCEINLINE bool IsStartMenuActive() const { return bStartMenuActive; }
	FORCEINLINE bool IsPauseMenuActive() const { return bPauseMenuActive; }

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

	/** ESC 暂停菜单（增强输入 IA_Pause） */
	void TogglePauseMenu();

private:
	void OpenInventory();
	void CloseInventory();
	UInventoryWidget* GetInventoryWidget();

	/** 菜单流程 */
	void ShowStartMenu();
	void OpenPauseMenu();
	void ClosePauseMenu();
	void ResumeGameplay();
	class UStartMenuWidget* GetStartMenuWidget();
	class UPauseMenuWidget* GetPauseMenuWidget();

	bool bStartMenuActive = false;
	bool bPauseMenuActive = false;

	UPROPERTY()
	UInventoryWidget* InventoryWidget = nullptr;

	bool bInventoryOpen = false;

	/** 死亡后自动重开关卡的延迟（秒）；<= 0 表示不自动重开，由死亡界面按钮触发重生 */
	UPROPERTY(EditDefaultsOnly, Category = "Death")
	float DeathRestartDelay = 0.f;

	/** 死亡界面（通常是 WBP_DeadWidget 子类）；未设置时进入 3 秒自动重开兜底 */
	UPROPERTY(EditDefaultsOnly, Category = "Death")
	TSubclassOf<UUserWidget> DeathScreenClass;

	FTimerHandle DeathRestartTimer;

	bool bDeathRestartPending = false;

	UPROPERTY()
	UUserWidget* DeathScreen = nullptr;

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

	/** ESC 暂停菜单（在 IMC_PlayerContext 里映射 Escape） */
	UPROPERTY(EditAnywhere, Category = "Inputs")
	UInputAction* PauseAction;

	UPROPERTY()
	APanLingCharacter* PanLingCharacter;
};
