// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/EnemyAIController.h"
#include "AI/EnemyBlackboardKeys.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BrainComponent.h"
#include "Enemys/EnemyCharacter.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AIPerceptionTypes.h"
#include "Perception/AISenseConfig_Damage.h"
#include "Perception/AISenseConfig_Sight.h"

AEnemyAIController::AEnemyAIController()
{
	// 视觉参数统一来自下方的 UPROPERTY（SightRadius / LoseSightRadius / PeripheralVisionAngle），
	// 蓝图子类（BP_EnemyController）可在类默认值里覆盖，BeginPlay 会再应用一次。
	SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
	SightConfig->SightRadius = SightRadius;
	SightConfig->LoseSightRadius = LoseSightRadius;
	SightConfig->PeripheralVisionAngleDegrees = PeripheralVisionAngle;
	SightConfig->SetMaxAge(5.f);
	SightConfig->DetectionByAffiliation.bDetectEnemies = true;
	SightConfig->DetectionByAffiliation.bDetectNeutrals = true;
	SightConfig->DetectionByAffiliation.bDetectFriendlies = true;

	// 痛觉：被攻击时把攻击者设为目标（伤害事件由 AEnemyCharacter::TakeDamage 上报）
	DamageConfig = CreateDefaultSubobject<UAISenseConfig_Damage>(TEXT("DamageConfig"));
	DamageConfig->SetMaxAge(5.f);

	AIPerception = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("AIPerception"));
	AIPerception->ConfigureSense(*SightConfig);
	AIPerception->ConfigureSense(*DamageConfig);
	AIPerception->SetDominantSense(SightConfig->GetSenseImplementation());
	SetPerceptionComponent(*AIPerception);
}

void AEnemyAIController::BeginPlay()
{
	Super::BeginPlay();

	// 应用蓝图里覆盖的视觉参数（构造时用的是属性默认值）
	if (AIPerception && SightConfig)
	{
		SightConfig->SightRadius = SightRadius;
		SightConfig->LoseSightRadius = LoseSightRadius;
		SightConfig->PeripheralVisionAngleDegrees = PeripheralVisionAngle;
		AIPerception->ConfigureSense(*SightConfig);

		UE_LOG(LogTemp, Log, TEXT("AEnemyAIController: %s 视觉参数 SightRadius=%.0f LoseSightRadius=%.0f FOV=%.0f"),
			GetPawn() ? *GetPawn()->GetName() : TEXT("None"),
			SightConfig->SightRadius,
			SightConfig->LoseSightRadius,
			SightConfig->PeripheralVisionAngleDegrees);
	}

	if (UAIPerceptionComponent* PerceptionComp = GetPerceptionComponent())
	{
		PerceptionComp->OnTargetPerceptionUpdated.AddDynamic(this, &AEnemyAIController::HandleTargetPerceptionUpdated);
	}
}

void AEnemyAIController::HandleTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	if (!IsValid(Actor) || !Actor->ActorHasTag(FName("EngageableTarget")))
	{
		return;
	}

	// 只处理“感知成功”的事件；失去视觉不在这里清目标，
	// 由 Update Combat 服务按 LoseSightRadius 脱战（每 0.25s 检查一次）
	if (!Stimulus.WasSuccessfullySensed())
	{
		return;
	}

	if (AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(GetPawn()))
	{
		Enemy->SetCombatTarget(Actor);
	}

	// 立即写黑板，行为树下一帧就能用；Update Combat 也会再同步一次
	if (UBlackboardComponent* BlackboardComp = GetBlackboardComponent())
	{
		BlackboardComp->SetValueAsObject(EnemyBlackboardKeys::TargetActor, Actor);
	}
}

void AEnemyAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	StartBehaviorFromPawn(InPawn);
}

void AEnemyAIController::OnUnPossess()
{
	StopEnemyBehavior();

	Super::OnUnPossess();
}

void AEnemyAIController::StartBehaviorFromPawn(APawn* InPawn)
{
	AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(InPawn);
	if (!Enemy)
	{
		return;
	}

	// 控制器上指定优先，其次使用敌人类上的配置
	UBehaviorTree* BehaviorTreeToRun = BehaviorTreeAsset ? BehaviorTreeAsset.Get() : Enemy->GetBehaviorTreeAsset();
	if (!BehaviorTreeToRun)
	{
		// 行为树是敌人唯一的 AI 来源：没配置时敌人不会行动
		UE_LOG(LogTemp, Warning, TEXT("AEnemyAIController: %s 未配置行为树，敌人将不会行动。"), *Enemy->GetName());
		return;
	}

	StartEnemyBehavior(BehaviorTreeToRun);
}

bool AEnemyAIController::StartEnemyBehavior(UBehaviorTree* BehaviorTreeToRun)
{
	if (!BehaviorTreeToRun)
	{
		return false;
	}

	if (!BehaviorTreeToRun->BlackboardAsset)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("AEnemyAIController: 行为树 %s 没有设置黑板资产，无法启动。"),
			*BehaviorTreeToRun->GetName());
		return false;
	}

	bUsingBehaviorTree = RunBehaviorTree(BehaviorTreeToRun);

	if (bUsingBehaviorTree)
	{
		UE_LOG(LogTemp, Log, TEXT("AEnemyAIController: 已为 %s 启动行为树 %s"),
			*GetPawn()->GetName(), *BehaviorTreeToRun->GetName());
	}

	// 黑板键约定：没有黑板键时服务/任务会静默跳过，这里给出提示
	if (bUsingBehaviorTree)
	{
		if (UBlackboardComponent* BlackboardComponent = GetBlackboardComponent())
		{
			if (BlackboardComponent->GetKeyID(EnemyBlackboardKeys::TargetActor) == FBlackboard::InvalidKey)
			{
				UE_LOG(LogTemp, Warning,
					TEXT("AEnemyAIController: 黑板缺少键 %s，行为树服务将不会写入战斗数据。"),
					*EnemyBlackboardKeys::TargetActor.ToString());
			}
		}
	}

	return bUsingBehaviorTree;
}

void AEnemyAIController::StopEnemyBehavior()
{
	if (!bUsingBehaviorTree)
	{
		return;
	}

	if (UBrainComponent* Brain = GetBrainComponent())
	{
		Brain->StopLogic(TEXT("EnemyBehaviorStopped"));
	}

	bUsingBehaviorTree = false;
}
