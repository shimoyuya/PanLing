// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/BTTask_Attack.h"
#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "Enemys/EnemyCharacter.h"

UBTTask_Attack::UBTTask_Attack()
{
	NodeName = TEXT("Enemy Attack");
}

EBTNodeResult::Type UBTTask_Attack::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	AEnemyCharacter* Enemy = AIController ? Cast<AEnemyCharacter>(AIController->GetPawn()) : nullptr;

	if (!Enemy || !Enemy->CanPerformAttack())
	{
		return EBTNodeResult::Failed;
	}

	Enemy->PerformAttack();
	return EBTNodeResult::Succeeded;
}

FString UBTTask_Attack::GetStaticDescription() const
{
	return TEXT("对当前战斗目标发动一次攻击（不在攻击距离或正在攻击时返回 Failed）");
}
