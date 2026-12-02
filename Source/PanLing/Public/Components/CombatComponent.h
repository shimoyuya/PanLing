// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CombatComponent.generated.h"

class APanLingCharacter;

/**
 * 角色的战斗与锁敌逻辑：
 * - 攻击、连段、闪避与体力消耗/恢复
 * - 锁定目标的选择、切换、相机跟随与脱锁判定
 *
 * 组件只做战斗决策；动画蒙太奇、属性与场景组件仍由 APanLingCharacter 提供。
 */
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class PANLING_API UCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCombatComponent();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** 玩家输入入口（由角色转发） */
	void Attack();
	void Dodge();
	void ToggleLock();

	/** 清空锁定并恢复自由移动（角色死亡/离开战斗时调用） */
	void ClearLockOn();

	/** 动画通知入口（由角色转发） */
	void AttackEnd();
	void DodgeEnd();
	void EnableCombo();
	void DisableCombo();

	/** 当前是否可以发起或接续攻击 */
	bool CanAttack() const;

	FORCEINLINE AActor* GetLockTarget() const { return CurrentLockTarget; }

	/** 锁定检测半径 */
	UPROPERTY(EditAnywhere, Category = "LockOn")
	double LockDistance = 1000.0;

	/** 超过该距离自动脱锁 */
	UPROPERTY(EditAnywhere, Category = "LockOn")
	double MaxLockBreakDistance = 1250.0;

	/** 闪避结束后延迟多少秒才开始恢复体力 */
	UPROPERTY(EditAnywhere, Category = "Combat")
	float StaminaRegenDelay = 0.75f;

protected:
	virtual void BeginPlay() override;

private:
	void UpdateStamina(float DeltaTime);
	bool CanRegenStamina();
	bool HasEnoughStamina() const;
	bool IsOccupied() const;

	void PlayComboAttackMontage();
	void UpdateCombatTarget();

	/** 锁敌 */
	TArray<AActor*> FindBestLockTargets();
	void UpdateCurrentLockTarget();
	void UpdateLockOnCameraView(float DeltaTime);
	void CheckLockTarget();
	void ShowLockTargetWidget();
	void HideLockTargetWidget();

	UPROPERTY()
	APanLingCharacter* OwnerCharacter = nullptr;

	UPROPERTY()
	AActor* CurrentLockTarget = nullptr;

	/** 体力恢复延迟的剩余时间（秒）；闪避期间每帧重置 */
	double StaminaRegenDelayRemaining = 0.0;

	bool bCanCombo = false;
	int32 ComboSection = 0;
};
