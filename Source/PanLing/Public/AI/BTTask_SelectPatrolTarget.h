// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "BTTask_SelectPatrolTarget.generated.h"

/**
 * 巡逻选点任务：每次执行都从敌人身上的 PatrolTargets 里挑一个新的巡逻点写入黑板。
 *
 * 与 Update Combat 服务的“到达后自动换点”不同，这个任务是**每次进入循环就换点**，
 * 因此不依赖敌人是否真的走到了上一个点（适合配合 Move To + Wait 组成巡逻循环）。
 * 使用时建议把 Update Combat 的“自动分配巡逻点”关掉，避免两套逻辑互相覆盖。
 */
UCLASS()
class PANLING_API UBTTask_SelectPatrolTarget : public UBTTask_BlackboardBase
{
	GENERATED_BODY()

public:
	UBTTask_SelectPatrolTarget();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual FString GetStaticDescription() const override;
};
