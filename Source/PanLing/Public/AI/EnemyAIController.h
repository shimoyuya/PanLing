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
 * 视觉丢失（墙体遮挡/超出 LoseSightRadius）时把最后目击位置写入黑板 FinalTargetLocation，
 * 由行为树的搜索分支移动过去；行为树与黑板资产都配置好后，OnPossess 会直接 RunBehaviorTree。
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
	/** AI 感知回调：视觉/痛觉成功时更新战斗目标；视觉丢失时写入 FinalTargetLocation 并清空 TargetActor */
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

	/** 周期检查当前目标是否还在视觉中：丢失时记录 FinalTargetLocation 并清空目标 */
	void CheckTargetSight();

	/** 到达最后目击位置后清空 FinalTargetLocation，让行为树搜索分支自然结束 */
	void CheckFinalTargetLocationArrival();

	/** 清空战斗目标与黑板 TargetActor */
	void ClearCombatTarget();

	/** 把最后目击位置写入黑板 FinalTargetLocation（Vector 键，供行为树的搜索分支使用） */
	void RecordFinalTargetLocation(const FVector& Location);

	/** 把 FinalTargetLocation 置为无效位置（FAISystem::InvalidLocation），表示没有待搜索位置 */
	void ClearFinalTargetLocation();

	/** 最后目击位置（视觉/痛觉成功时更新） */
	FVector LastSeenLocation = FVector::ZeroVector;

	bool bHasLastSeenLocation = false;

	/** 最近一次受击（痛觉成功）的世界时间 */
	float LastDamageTime = -1000.f;

	/** 上一帧是否还有战斗目标：用于在目标被服务提前清空时补写最后目击位置 */
	bool bHadTarget = false;

	/** 黑板缺少 FinalTargetLocation 键时只警告一次 */
	bool bWarnedMissingFinalTargetKey = false;

	FTimerHandle SightCheckTimer;

	/** 视觉检查间隔（秒） */
	UPROPERTY(EditDefaultsOnly, Category = "AI|Perception")
	float SightCheckInterval = 0.2f;

	/** 到达最后目击位置的判定半径，进入后清空 FinalTargetLocation */
	UPROPERTY(EditDefaultsOnly, Category = "AI|Perception")
	float FinalTargetLocationArriveRadius = 150.f;

	/** 受击后目标至少保留的时间（秒）：背后被攻击时先转身还手，超时后再转搜索 */
	UPROPERTY(EditDefaultsOnly, Category = "AI|Perception")
	float DamageTargetHoldTime = 2.f;

	bool bUsingBehaviorTree = false;
};
