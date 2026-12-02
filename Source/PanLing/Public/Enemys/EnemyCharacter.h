// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Characters/BaseCharacter.h"
#include "Characters/CharacterTypes.h"
#include "Interfaces/LockInterface.h"
#include "EnemyCharacter.generated.h"

class UAnimMontage;
class UHealthBarComponent;
class UWidgetComponent;
class UBehaviorTree;

/**
 * 敌人角色。
 *
 * 行为决策（移动/巡逻/追击/攻击节奏）全部由 AEnemyAIController + 行为树负责；
 * 这里只保留战斗表现（攻击蒙太奇、受击、死亡、血条、武器）以及行为树需要的数据接口。
 */
UCLASS()
class PANLING_API AEnemyCharacter : public ABaseCharacter, public ILockInterface
{
	GENERATED_BODY()

public:
	AEnemyCharacter();
	/** <AActor> */
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;
	virtual void Destroyed() override;
	/** </AActor> */

	/** <IHitInterface> */
	virtual void GetHit_Implementation(const FVector& ImpactPoint, AActor* Hitter) override;
	virtual FVector GetLockTargetLocation() override;
	/** </IHitInterface> */

	virtual void ShowLockedWidget() override;
	virtual void HideLockedWidget() override;

	/** 行为树服务/任务使用：当前是否允许发动攻击 */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool CanPerformAttack();

	/** 行为树任务使用：发起一次攻击（播放攻击蒙太奇并进入 Engaged） */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void PerformAttack();

	FORCEINLINE EEnemyState GetEnemyState() const { return EnemyState; }
	FORCEINLINE bool IsDeadState() const { return EnemyState == EEnemyState::EES_Dead; }

	/** 行为树资产（在 BP_Berserker 上指定，由 AEnemyAIController 在 OnPossess 时启动） */
	FORCEINLINE UBehaviorTree* GetBehaviorTreeAsset() const { return BehaviorTreeAsset; }

	/** 行为树巡逻分支：随机挑一个巡逻点（排除当前点；只有一个点时回到该点）并记录为当前巡逻点 */
	UFUNCTION(BlueprintCallable, Category = "AI")
	AActor* PickNextPatrolTarget();

	/** 判定“已到达巡逻点”的半径 */
	FORCEINLINE double GetPatrolRadius() const { return PatrolRadius; }

protected:
	/** <AActor> */
	virtual void BeginPlay() override;
	/** </AActor> */

	/** <ABaseCharacter> */
	virtual void Die_Implementation() override;
	virtual void Attack() override;
	virtual bool CanAttack() override;
	virtual void AttackEnd() override;
	virtual void HandleDamage(float DamageAmount) override;
	/** </ABaseCharacter> */

	UPROPERTY(BlueprintReadOnly, VisibleAnywhere)
	EEnemyState EnemyState = EEnemyState::EES_Patrolling;

private:
	/** 行为树资产：由 AEnemyAIController 启动；未指定时敌人不会行动 */
	UPROPERTY(EditDefaultsOnly, Category = "AI")
	TObjectPtr<UBehaviorTree> BehaviorTreeAsset;

	/** 任务系统使用的敌人 ID（与杀敌任务的 TargetID 对应），在 BP 里配置 */
	UPROPERTY(EditDefaultsOnly, Category = "Quest")
	FName EnemyID;

	void HideHealthBar();
	void ShowHealthBar();
	void SpawnDefaultWeapon();

	/** 攻击蒙太奇结束/被打断时复位攻击状态（蒙太奇被 Stop 时不会触发 AttackEnd 通知） */
	UFUNCTION()
	void HandleAttackMontageBlendingOut(UAnimMontage* Montage, bool bInterrupted);

	UPROPERTY(VisibleAnywhere)
	UHealthBarComponent* HealthBarWidget;

	UPROPERTY(VisibleAnywhere)
	UWidgetComponent* LockWidget;

	UPROPERTY(EditAnywhere, Category = "Combat")
	TSubclassOf<class AWeapon> WeaponClass;

	/** 进入该距离内才允许攻击（行为树服务的 CanAttack 也用它） */
	UPROPERTY(EditAnywhere, Category = "Combat")
	double AttackRadius = 250.f;

	UPROPERTY(EditInstanceOnly, Category = "AI Navigation")
	AActor* PatrolTarget;

	UPROPERTY(EditInstanceOnly, Category = "AI Navigation")
	TArray<AActor*> PatrolTargets;

	/**
	 * 实例上没有配置 PatrolTargets 时，是否自动使用关卡里的 TargetPoint 作为巡逻点。
	 * 便于快速搭行为树，正式关卡建议显式配置 PatrolTargets。
	 */
	UPROPERTY(EditDefaultsOnly, Category = "AI Navigation")
	bool bAutoDiscoverPatrolPoints = true;

	/** 只提示一次“没有可用巡逻点”，避免日志刷屏 */
	bool bWarnedNoPatrolPoints = false;

	/** 判定“已到达巡逻点”的半径 */
	UPROPERTY(EditAnywhere, Category = "AI Navigation")
	double PatrolRadius = 200.f;

	UPROPERTY(EditAnywhere, Category = "Combat")
	float DeathLifeSpan = 8.f;
};
