// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/BTTask_SelectPatrolTarget.h"
#include "AI/EnemyBlackboardKeys.h"
#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Enemys/EnemyCharacter.h"

UBTTask_SelectPatrolTarget::UBTTask_SelectPatrolTarget()
{
	NodeName = TEXT("Select Patrol Target");

	// 默认写入 PatrolTarget 键，可在行为树节点里改成别的键
	BlackboardKey.SelectedKeyName = EnemyBlackboardKeys::PatrolTarget;
	BlackboardKey.AddObjectFilter(this,
		GET_MEMBER_NAME_CHECKED(UBTTask_SelectPatrolTarget, BlackboardKey),
		AActor::StaticClass());
}

EBTNodeResult::Type UBTTask_SelectPatrolTarget::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	AEnemyCharacter* Enemy = AIController ? Cast<AEnemyCharacter>(AIController->GetPawn()) : nullptr;
	if (!Enemy || !Blackboard)
	{
		return EBTNodeResult::Failed;
	}

	const FName KeyName = GetSelectedBlackboardKey();
	const FName PatrolKey = KeyName.IsNone() ? EnemyBlackboardKeys::PatrolTarget : KeyName;
	if (Blackboard->GetKeyID(PatrolKey) == FBlackboard::InvalidKey)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("UBTTask_SelectPatrolTarget: 黑板缺少键 %s"),
			*PatrolKey.ToString());
		return EBTNodeResult::Failed;
	}

	AActor* NextPatrolTarget = Enemy->PickNextPatrolTarget();
	Blackboard->SetValueAsObject(PatrolKey, NextPatrolTarget);

	if (!IsValid(NextPatrolTarget))
	{
		return EBTNodeResult::Failed;
	}

	UE_LOG(LogTemp, Log, TEXT("%s: 选择巡逻点 %s"), *Enemy->GetName(), *NextPatrolTarget->GetName());
	return EBTNodeResult::Succeeded;
}

FString UBTTask_SelectPatrolTarget::GetStaticDescription() const
{
	return FString::Printf(TEXT("从敌人 PatrolTargets 中挑一个新的巡逻点写入 %s"),
		*GetSelectedBlackboardKey().ToString());
}
