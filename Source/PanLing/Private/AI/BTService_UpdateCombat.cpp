// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/BTService_UpdateCombat.h"
#include "AI/EnemyAIController.h"
#include "AI/EnemyBlackboardKeys.h"
#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Engine/World.h"
#include "Enemys/EnemyCharacter.h"

namespace
{
	void SetBlackboardObject(UBlackboardComponent* Blackboard, const FName& KeyName, UObject* Value)
	{
		if (Blackboard && !KeyName.IsNone() && Blackboard->GetKeyID(KeyName) != FBlackboard::InvalidKey)
		{
			Blackboard->SetValueAsObject(KeyName, Value);
		}
	}

	void SetBlackboardFloat(UBlackboardComponent* Blackboard, const FName& KeyName, float Value)
	{
		if (Blackboard && !KeyName.IsNone() && Blackboard->GetKeyID(KeyName) != FBlackboard::InvalidKey)
		{
			Blackboard->SetValueAsFloat(KeyName, Value);
		}
	}

	void SetBlackboardBool(UBlackboardComponent* Blackboard, const FName& KeyName, bool bValue)
	{
		if (Blackboard && !KeyName.IsNone() && Blackboard->GetKeyID(KeyName) != FBlackboard::InvalidKey)
		{
			Blackboard->SetValueAsBool(KeyName, bValue);
		}
	}

	void SetBlackboardEnum(UBlackboardComponent* Blackboard, const FName& KeyName, uint8 Value)
	{
		if (Blackboard && !KeyName.IsNone() && Blackboard->GetKeyID(KeyName) != FBlackboard::InvalidKey)
		{
			Blackboard->SetValueAsEnum(KeyName, Value);
		}
	}
}

UBTService_UpdateCombat::UBTService_UpdateCombat()
{
	NodeName = TEXT("Update Combat");
	Interval = 0.25f;
	RandomDeviation = 0.05f;

	// 继承来的 BlackboardKey 默认当作目标 Actor 键
	BlackboardKey.SelectedKeyName = EnemyBlackboardKeys::TargetActor;
	BlackboardKey.AddObjectFilter(this,
		GET_MEMBER_NAME_CHECKED(UBTService_UpdateCombat, BlackboardKey),
		AActor::StaticClass());
}

void UBTService_UpdateCombat::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	AAIController* AIController = OwnerComp.GetAIOwner();
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	AEnemyCharacter* Enemy = AIController ? Cast<AEnemyCharacter>(AIController->GetPawn()) : nullptr;
	if (!Enemy || !Blackboard)
	{
		return;
	}

	const FName SelectedKey = GetSelectedBlackboardKey();
	const FName TargetKey = SelectedKey.IsNone() ? EnemyBlackboardKeys::TargetActor : SelectedKey;

	// 目标由控制器的 AI 感知（视觉/痛觉）写入；这里只做同步与失效清理
	AActor* Target = Enemy->GetCombatTarget();
	if (!IsValid(Target) || Target->ActorHasTag(FName("Dead")))
	{
		Target = Cast<AActor>(Blackboard->GetValueAsObject(TargetKey));
		if (IsValid(Target) && Target->ActorHasTag(FName("Dead")))
		{
			Target = nullptr;
		}

		Enemy->SetCombatTarget(Target);
	}

	float Distance = TNumericLimits<float>::Max();
	if (IsValid(Target))
	{
		Distance = Enemy->GetDistanceTo(Target);
	}

	// 脱战距离：优先用节点上配置的 MaxChaseDistance；未配置时使用控制器的 LoseSightRadius
	float EffectiveChaseDistance = MaxChaseDistance;
	if (EffectiveChaseDistance <= 0.f)
	{
		if (const AEnemyAIController* EnemyAIController = Cast<AEnemyAIController>(OwnerComp.GetAIOwner()))
		{
			EffectiveChaseDistance = EnemyAIController->GetLoseSightRadius();
		}
	}

	if (IsValid(Target) && EffectiveChaseDistance > 0.f && Distance > EffectiveChaseDistance)
	{
		UE_LOG(LogTemp, Log, TEXT("%s: 目标超出脱战距离（%.0f > %.0f），清空 TargetActor"),
			*Enemy->GetName(), Distance, EffectiveChaseDistance);

		Target = nullptr;
		Distance = TNumericLimits<float>::Max();
		Enemy->SetCombatTarget(nullptr);
	}

	// 没有战斗目标时维护巡逻点，供行为树的巡逻分支使用
	if (!IsValid(Target) && bAutoAssignPatrolTarget)
	{
		AActor* CurrentPatrolTarget = Cast<AActor>(Blackboard->GetValueAsObject(EnemyBlackboardKeys::PatrolTarget));
		if (!IsValid(CurrentPatrolTarget) || Enemy->GetDistanceTo(CurrentPatrolTarget) <= Enemy->GetPatrolRadius())
		{
			AActor* NewPatrolTarget = Enemy->PickNextPatrolTarget();
			SetBlackboardObject(Blackboard, EnemyBlackboardKeys::PatrolTarget, NewPatrolTarget);

			// 只在真正变化时打日志，方便确认巡逻点是否被写入
			if (NewPatrolTarget != CurrentPatrolTarget)
			{
				UE_LOG(LogTemp, Log, TEXT("%s: 巡逻点更新为 %s"),
					*Enemy->GetName(),
					NewPatrolTarget ? *NewPatrolTarget->GetName() : TEXT("None"));
			}
		}
	}

	// 调试：每 2 秒打印当前巡逻点与距离，确认敌人是否在接近巡逻点
	if (bLogPatrolDebug)
	{
		const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
		static double LastPatrolLogTime = -100.0;
		if (Now - LastPatrolLogTime >= 2.0)
		{
			LastPatrolLogTime = Now;
			const AActor* DebugPatrolTarget = Cast<AActor>(Blackboard->GetValueAsObject(EnemyBlackboardKeys::PatrolTarget));
			UE_LOG(LogTemp, Log, TEXT("%s: PatrolTarget=%s 距离=%.0f 换点阈值=%.0f"),
				*Enemy->GetName(),
				DebugPatrolTarget ? *DebugPatrolTarget->GetName() : TEXT("None"),
				DebugPatrolTarget ? Enemy->GetDistanceTo(DebugPatrolTarget) : -1.f,
				Enemy->GetPatrolRadius());
		}
	}

	SetBlackboardObject(Blackboard, TargetKey, Target);
	SetBlackboardFloat(Blackboard, EnemyBlackboardKeys::DistanceToTarget, Distance);
	SetBlackboardBool(Blackboard, EnemyBlackboardKeys::CanAttack, Enemy->CanPerformAttack());
	SetBlackboardBool(Blackboard, EnemyBlackboardKeys::IsDead, Enemy->IsDeadState());
	SetBlackboardEnum(Blackboard, EnemyBlackboardKeys::EnemyState, static_cast<uint8>(Enemy->GetEnemyState()));
}

FString UBTService_UpdateCombat::GetStaticDescription() const
{
	return FString::Printf(TEXT("写入黑板：%s / %s / %s / %s / %s / %s"),
		*EnemyBlackboardKeys::TargetActor.ToString(),
		*EnemyBlackboardKeys::PatrolTarget.ToString(),
		*EnemyBlackboardKeys::DistanceToTarget.ToString(),
		*EnemyBlackboardKeys::CanAttack.ToString(),
		*EnemyBlackboardKeys::EnemyState.ToString(),
		*EnemyBlackboardKeys::IsDead.ToString());
}
