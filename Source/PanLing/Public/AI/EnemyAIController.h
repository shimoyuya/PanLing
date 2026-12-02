// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "EnemyAIController.generated.h"

class AEnemyCharacter;
class UBehaviorTree;
class UAIPerceptionComponent;
class UAISenseConfig_Sight;
class UAISenseConfig_Damage;
struct FAIStimulus;

/**
 * 敌人在行为树驱动下的 AI 控制器。
 *
 * 感知（视觉 + 痛觉）也放在这里：感知成功后更新角色的战斗目标与黑板 TargetActor；
 * 行为树与黑板资产都配置好后，OnPossess 会直接 RunBehaviorTree；
 * 未配置行为树时敌人不会行动（敌人角色本身不再包含手写 AI 状态机）。
 */
UCLASS()
class PANLING_API AEnemyAIController : public AAIController
{
	GENERATED_BODY()

public:
	AEnemyAIController();

	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	virtual void BeginPlay() override;

	/** 启动行为树；行为树与其黑板资产都有效时才返回 true */
	bool StartEnemyBehavior(UBehaviorTree* BehaviorTreeToRun);

	/** 停止行为树（例如敌人死亡），避免继续驱动已死亡的敌人 */
	void StopEnemyBehavior();

	/** 行为树是否正在驱动该敌人 */
	FORCEINLINE bool IsUsingBehaviorTree() const { return bUsingBehaviorTree; }

	/** 未在敌人身上指定时，也可以直接在控制器（子类）上指定行为树 */
	UPROPERTY(EditDefaultsOnly, Category = "AI")
	TObjectPtr<UBehaviorTree> BehaviorTreeAsset;

	/** 视觉半径 */
	UPROPERTY(EditDefaultsOnly, Category = "AI|Perception")
	float SightRadius = 800.f;

	/** 失去视觉的半径 */
	UPROPERTY(EditDefaultsOnly, Category = "AI|Perception")
	float LoseSightRadius = 1000.f;

	/** 外周视野角度（默认沿用原 PawnSensing 的 45°） */
	UPROPERTY(EditDefaultsOnly, Category = "AI|Perception")
	float PeripheralVisionAngle = 45.f;

	/** 供 Update Combat 服务读取：超出该距离即视为丢失目标 */
	FORCEINLINE float GetLoseSightRadius() const { return LoseSightRadius; }

protected:
	/** AI 感知回调：视觉/痛觉感知成功后更新战斗目标与 TargetActor */
	UFUNCTION()
	void HandleTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);

	UPROPERTY(VisibleAnywhere, Category = "AI")
	TObjectPtr<UAIPerceptionComponent> AIPerception;

	UPROPERTY()
	TObjectPtr<UAISenseConfig_Sight> SightConfig;

	UPROPERTY()
	TObjectPtr<UAISenseConfig_Damage> DamageConfig;

private:
	void StartBehaviorFromPawn(APawn* InPawn);

	bool bUsingBehaviorTree = false;
};
