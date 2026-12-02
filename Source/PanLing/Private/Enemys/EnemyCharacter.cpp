// Fill out your copyright notice in the Description page of Project Settings.


#include "Enemys/EnemyCharacter.h"
#include "AI/EnemyAIController.h"
#include "Animation/AnimInstance.h"
#include "Components/AttributeComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/TargetPoint.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HUD/HealthBarComponent.h"
#include "Items/Weapons/Weapon.h"
#include "Kismet/GameplayStatics.h"
#include "Perception/AISense_Damage.h"
#include "Subsystems/PLGYQuestSubsystem.h"

AEnemyCharacter::AEnemyCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetMesh()->SetCollisionObjectType(ECollisionChannel::ECC_WorldDynamic);
	GetMesh()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility, ECollisionResponse::ECR_Block);
	GetMesh()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Ignore);
	GetMesh()->SetGenerateOverlapEvents(true);

	HealthBarWidget = CreateDefaultSubobject<UHealthBarComponent>(TEXT("HealthBar"));
	HealthBarWidget->SetupAttachment(GetRootComponent());

	LockWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("LockWidget"));
	LockWidget->SetupAttachment(GetRootComponent());
	LockWidget->SetWidgetSpace(EWidgetSpace::Screen);

	GetCharacterMovement()->bOrientRotationToMovement = true;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	bUseControllerRotationYaw = false;

	// 行为树与 AI 感知都由该控制器负责
	AIControllerClass = AEnemyAIController::StaticClass();
}

void AEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();

	HideHealthBar();
	HideLockedWidget();
	SpawnDefaultWeapon();

	Tags.Add(FName("Enemy"));
}

float AEnemyCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	HandleDamage(DamageAmount);

	// 痛觉：把伤害事件上报给 AI 感知系统，由 AEnemyAIController 更新 TargetActor
	if (EventInstigator && EventInstigator->GetPawn())
	{
		UAISense_Damage::ReportDamageEvent(
			this,
			this,
			EventInstigator->GetPawn(),
			DamageAmount,
			GetActorLocation(),
			GetActorLocation());
	}

	return DamageAmount;
}

void AEnemyCharacter::Destroyed()
{
	if (EquippedWeapon)
	{
		EquippedWeapon->Destroy();
	}
}

void AEnemyCharacter::GetHit_Implementation(const FVector& ImpactPoint, AActor* Hitter)
{
	Super::GetHit_Implementation(ImpactPoint, Hitter);

	if (!IsDeadState())
	{
		ShowHealthBar();
	}

	SetWeaponCollisionEnabled(ECollisionEnabled::NoCollision);
	StopAttackMontage();

	// 受击打断攻击时蒙太奇被 Stop，不会触发 AttackEnd 通知，这里立即复位
	if (EnemyState == EEnemyState::EES_Engaged || EnemyState == EEnemyState::EES_Attacking)
	{
		EnemyState = EEnemyState::EES_NoState;
	}
}

FVector AEnemyCharacter::GetLockTargetLocation()
{
	return GetActorLocation();
}

void AEnemyCharacter::ShowLockedWidget()
{
	if (LockWidget)
	{
		LockWidget->SetVisibility(true);
	}
}

void AEnemyCharacter::HideLockedWidget()
{
	if (LockWidget)
	{
		LockWidget->SetVisibility(false);
	}
}

void AEnemyCharacter::Die_Implementation()
{
	const bool bAlreadyDead = IsDeadState();

	Super::Die_Implementation();

	EnemyState = EEnemyState::EES_Dead;
	HideHealthBar();
	SetLifeSpan(DeathLifeSpan);
	GetCharacterMovement()->bOrientRotationToMovement = false;
	SetWeaponCollisionEnabled(ECollisionEnabled::NoCollision);

	// 停止行为树，避免死亡的敌人继续攻击/移动
	if (AEnemyAIController* EnemyAIController = Cast<AEnemyAIController>(GetController()))
	{
		EnemyAIController->StopEnemyBehavior();
	}

	// 任务系统：击杀上报（死亡逻辑可能被重复调用，只上报一次）
	if (!bAlreadyDead && !EnemyID.IsNone())
	{
		if (UPLGYQuestSubsystem* QuestSubsystem = UPLGYQuestSubsystem::Get(this))
		{
			QuestSubsystem->NotifyEnemyKilled(EnemyID);
		}
	}
}

void AEnemyCharacter::Attack()
{
	Super::Attack();

	if (CombatTarget == nullptr)
	{
		return;
	}

	// 没有配置攻击蒙太奇时不要进入 Engaged，否则状态会永远卡在攻击中
	if (!AttackMontage || AttackMontageSections.Num() == 0)
	{
		return;
	}

	// 攻击被打断（受击/死亡/被其它蒙太奇覆盖）时蒙太奇不会触发 AttackEnd 通知，
	// 监听混合结束，保证 Engaged 一定会被复位
	if (UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
	{
		AnimInstance->OnMontageBlendingOut.AddUniqueDynamic(this, &AEnemyCharacter::HandleAttackMontageBlendingOut);
	}

	EnemyState = EEnemyState::EES_Engaged;
	PlayAttackMontage();
}

void AEnemyCharacter::HandleAttackMontageBlendingOut(UAnimMontage* Montage, bool bInterrupted)
{
	if (Montage != AttackMontage)
	{
		return;
	}

	// 只复位攻击相关状态；死亡等状态不能被覆盖
	if (EnemyState == EEnemyState::EES_Engaged || EnemyState == EEnemyState::EES_Attacking)
	{
		EnemyState = EEnemyState::EES_NoState;
	}
}

bool AEnemyCharacter::CanAttack()
{
	if (!IsValid(CombatTarget))
	{
		return false;
	}

	if (EnemyState == EEnemyState::EES_Dead ||
		EnemyState == EEnemyState::EES_Attacking ||
		EnemyState == EEnemyState::EES_Engaged)
	{
		return false;
	}

	// 只用距离判断攻击范围：行为树的移动由 Move To 节点负责
	const double DistanceSquared = FVector::DistSquared(GetActorLocation(), CombatTarget->GetActorLocation());
	return DistanceSquared <= FMath::Square(AttackRadius);
}

void AEnemyCharacter::AttackEnd()
{
	// 死亡后迟到的蒙太奇通知不能把状态改回 NoState
	if (EnemyState == EEnemyState::EES_Dead)
	{
		return;
	}

	EnemyState = EEnemyState::EES_NoState;
}

void AEnemyCharacter::HandleDamage(float DamageAmount)
{
	Super::HandleDamage(DamageAmount);

	if (Attributes && HealthBarWidget)
	{
		HealthBarWidget->setHealthPercent(Attributes->GetHealthPercent());
	}
}

void AEnemyCharacter::HideHealthBar()
{
	if (HealthBarWidget)
	{
		HealthBarWidget->SetVisibility(false);
	}
}

void AEnemyCharacter::ShowHealthBar()
{
	if (HealthBarWidget)
	{
		HealthBarWidget->SetVisibility(true);
	}
}

void AEnemyCharacter::SpawnDefaultWeapon()
{
	UWorld* World = GetWorld();
	if (World && WeaponClass)
	{
		AWeapon* DefaultWeapon = World->SpawnActor<AWeapon>(WeaponClass);
		DefaultWeapon->Equip(GetMesh(), FName("WeaponSocket"), this, this);
		EquippedWeapon = DefaultWeapon;
	}
}

bool AEnemyCharacter::CanPerformAttack()
{
	return CanAttack();
}

void AEnemyCharacter::PerformAttack()
{
	Attack();
}

AActor* AEnemyCharacter::PickNextPatrolTarget()
{
	TArray<AActor*> Candidates;

	auto AddCandidate = [this, &Candidates](AActor* Candidate)
	{
		if (IsValid(Candidate) && Candidate != PatrolTarget)
		{
			Candidates.AddUnique(Candidate);
		}
	};

	for (AActor* Candidate : PatrolTargets)
	{
		AddCandidate(Candidate);
	}

	// 没有配置 PatrolTargets、但实例上设置了单个 PatrolTarget：直接用它
	if (Candidates.Num() == 0 && IsValid(PatrolTarget))
	{
		return PatrolTarget;
	}

	// 仍然没有：可选地把关卡里现成的 TargetPoint 当作巡逻点
	if (Candidates.Num() == 0 && bAutoDiscoverPatrolPoints)
	{
		TArray<AActor*> FoundPoints;
		UGameplayStatics::GetAllActorsOfClass(this, ATargetPoint::StaticClass(), FoundPoints);
		for (AActor* Candidate : FoundPoints)
		{
			AddCandidate(Candidate);
		}
	}

	if (Candidates.Num() > 0)
	{
		PatrolTarget = Candidates[FMath::RandRange(0, Candidates.Num() - 1)];
		return PatrolTarget;
	}

	if (!bWarnedNoPatrolPoints)
	{
		bWarnedNoPatrolPoints = true;
		UE_LOG(LogTemp, Warning,
			TEXT("%s: 没有可用的巡逻点。请在该实例的 AI Navigation → Patrol Targets 中添加 TargetPoint，或在关卡里放置 TargetPoint（自动发现已开启）。"),
			*GetName());
	}

	PatrolTarget = nullptr;
	return nullptr;
}
