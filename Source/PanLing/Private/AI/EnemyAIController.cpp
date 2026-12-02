// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/EnemyAIController.h"
#include "AI/EnemyBlackboardKeys.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "AITypes.h"
#include "BrainComponent.h"
#include "Engine/World.h"
#include "Enemys/EnemyCharacter.h"
#include "Perception/AISense_Damage.h"
#include "TimerManager.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AIPerceptionTypes.h"
#include "Perception/AISenseConfig_Damage.h"
#include "Perception/AISenseConfig_Sight.h"
#include "Perception/AISense_Sight.h"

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

	if (!Stimulus.WasSuccessfullySensed())
	{
		// 视觉丢失统一由 CheckTargetSight 周期检查处理：
		// 感知系统的 “丢失” 事件触发时机不稳定（视野边缘、矮墙、超距时可能不广播），
		// 不能作为唯一依据。
		return;
	}

	// 重新看见：清空“最后目击位置”，重新锁定目标
	ClearFinalTargetLocation();
	LastSeenLocation = Actor->GetActorLocation();
	bHasLastSeenLocation = true;

	// 痛觉刺激：记录受击时间，让敌人有一小段“还手时间”，不要因为看不见就立刻丢失目标
	if (GetWorld() && Stimulus.Type == UAISense::GetSenseID(UAISense_Damage::StaticClass()))
	{
		LastDamageTime = GetWorld()->GetTimeSeconds();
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

void AEnemyAIController::RecordFinalTargetLocation(const FVector& Location)
{
	UBlackboardComponent* BlackboardComp = GetBlackboardComponent();
	if (!BlackboardComp)
	{
		return;
	}

	if (BlackboardComp->GetKeyID(EnemyBlackboardKeys::FinalTargetLocation) == FBlackboard::InvalidKey)
	{
		if (!bWarnedMissingFinalTargetKey)
		{
			bWarnedMissingFinalTargetKey = true;
			UE_LOG(LogTemp, Warning,
				TEXT("AEnemyAIController: 黑板缺少 %s（Vector）键，无法记录最后目击位置。"),
				*EnemyBlackboardKeys::FinalTargetLocation.ToString());
		}
		return;
	}

	BlackboardComp->SetValueAsVector(EnemyBlackboardKeys::FinalTargetLocation, Location);

	// 读回一次，便于确认黑板键类型/名字是否正确
	const FVector StoredLocation = BlackboardComp->GetValueAsVector(EnemyBlackboardKeys::FinalTargetLocation);
	UE_LOG(LogTemp, Log, TEXT("%s: 记录 FinalTargetLocation=%s（读回=%s）"),
		*GetName(), *Location.ToCompactString(), *StoredLocation.ToCompactString());
}

void AEnemyAIController::ClearFinalTargetLocation()
{
	UBlackboardComponent* BlackboardComp = GetBlackboardComponent();
	if (BlackboardComp
		&& BlackboardComp->GetKeyID(EnemyBlackboardKeys::FinalTargetLocation) != FBlackboard::InvalidKey)
	{
		// Vector 键的 “Is Set” 判定依据是 FAISystem::IsValidLocation，
		// 因此清空要写入 InvalidLocation（FLT_MAX），而不是零向量。
		BlackboardComp->SetValueAsVector(EnemyBlackboardKeys::FinalTargetLocation, FAISystem::InvalidLocation);
	}
}

void AEnemyAIController::CheckFinalTargetLocationArrival()
{
	AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(GetPawn());
	UBlackboardComponent* BlackboardComp = GetBlackboardComponent();
	if (!Enemy || !BlackboardComp)
	{
		return;
	}

	if (BlackboardComp->GetKeyID(EnemyBlackboardKeys::FinalTargetLocation) == FBlackboard::InvalidKey)
	{
		return;
	}

	const FVector FinalLocation = BlackboardComp->GetValueAsVector(EnemyBlackboardKeys::FinalTargetLocation);
	if (!FAISystem::IsValidLocation(FinalLocation))
	{
		return;
	}

	const double Distance = FVector::Dist(Enemy->GetActorLocation(), FinalLocation);
	if (Distance <= FinalTargetLocationArriveRadius)
	{
		ClearFinalTargetLocation();
		UE_LOG(LogTemp, Log, TEXT("%s: 已到达最后目击位置，清空 FinalTargetLocation"), *Enemy->GetName());
	}
}

void AEnemyAIController::ClearCombatTarget()
{
	if (AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(GetPawn()))
	{
		Enemy->SetCombatTarget(nullptr);
	}

	if (UBlackboardComponent* BlackboardComp = GetBlackboardComponent())
	{
		BlackboardComp->ClearValue(EnemyBlackboardKeys::TargetActor);
	}
}

void AEnemyAIController::CheckTargetSight()
{
	AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(GetPawn());
	if (!Enemy)
	{
		return;
	}

	// 到达最后目击位置后清空，让行为树搜索分支自然结束并回到巡逻
	CheckFinalTargetLocationArrival();

	AActor* Target = Enemy->GetCombatTarget();
	if (!IsValid(Target))
	{
		// 目标可能已被 Update Combat 服务（超出 LoseSightRadius）或死亡逻辑清空：
		// 这里补写一次最后目击位置，保证行为树搜索分支仍有位置可用
		if (bHadTarget && bHasLastSeenLocation)
		{
			bHadTarget = false;
			RecordFinalTargetLocation(LastSeenLocation);
		}
		return;
	}

	bHadTarget = true;

	bool bStillSeen = false;
	if (UAIPerceptionComponent* PerceptionComp = GetPerceptionComponent())
	{
		TArray<AActor*> CurrentlySeen;
		PerceptionComp->GetCurrentlyPerceivedActors(UAISense_Sight::StaticClass(), CurrentlySeen);
		bStillSeen = CurrentlySeen.Contains(Target);
	}

	if (bStillSeen)
	{
		LastSeenLocation = Target->GetActorLocation();
		bHasLastSeenLocation = true;
		return;
	}

	// 刚被攻击：保留目标让敌人转身还手；超过保留时间后再转搜索
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	if (Now - LastDamageTime <= DamageTargetHoldTime)
	{
		return;
	}

	// 视觉丢失（墙后 / 超出 LoseSightRadius / 离开视野）：
	// 记录最后目击位置并清空目标，由行为树的搜索分支移动过去
	RecordFinalTargetLocation(bHasLastSeenLocation ? LastSeenLocation : Target->GetActorLocation());
	ClearCombatTarget();
	bHadTarget = false;
}

void AEnemyAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	StartBehaviorFromPawn(InPawn);

	// 周期检查目标是否仍在视觉中，不依赖感知“丢失”事件的触发时机
	GetWorldTimerManager().SetTimer(
		SightCheckTimer,
		this,
		&AEnemyAIController::CheckTargetSight,
		SightCheckInterval,
		true);
}

void AEnemyAIController::OnUnPossess()
{
	GetWorldTimerManager().ClearTimer(SightCheckTimer);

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
	GetWorldTimerManager().ClearTimer(SightCheckTimer);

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
