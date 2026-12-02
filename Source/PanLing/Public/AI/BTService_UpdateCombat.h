// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Services/BTService_BlackboardBase.h"
#include "BTService_UpdateCombat.generated.h"

class AEnemyCharacter;

/**
 * 定期把 AEnemyCharacter 的战斗状态写进黑板：
 * TargetActor / DistanceToTarget / CanAttack / EnemyState / IsDead（键名见 EnemyBlackboardKeys.h）。
 *
 * 继承来的 BlackboardKey 用作“目标 Actor”键，默认已填成 TargetActor。
 */
UCLASS()
class PANLING_API UBTService_UpdateCombat : public UBTService_BlackboardBase
{
	GENERATED_BODY()

public:
	UBTService_UpdateCombat();

	virtual FString GetStaticDescription() const override;

protected:
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

	/** 大于 0 时覆盖默认脱战距离；0 表示使用 AEnemyAIController 上配置的 LoseSightRadius */
	UPROPERTY(EditAnywhere, Category = "Combat")
	float MaxChaseDistance = 0.f;

	/**
	 * 没有战斗目标时自动维护 PatrolTarget 黑板键：
	 * 未设置或已到达当前巡逻点时，从敌人配置的 PatrolTargets 中挑下一个。
	 * 若你打算用自定义任务管理巡逻点，可以关掉它。
	 */
	UPROPERTY(EditAnywhere, Category = "Patrol")
	bool bAutoAssignPatrolTarget = true;

	/** 调试用：每 2 秒打印一次当前巡逻点与距离，确认敌人是否在接近巡逻点 */
	UPROPERTY(EditAnywhere, Category = "Patrol|Debug")
	bool bLogPatrolDebug = false;
};
