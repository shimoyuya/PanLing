// Fill out your copyright notice in the Description page of Project Settings.


#include "Components/CombatComponent.h"
#include "Characters/PanLingCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/AttributeComponent.h"
#include "Components/SphereComponent.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "Interfaces/LockInterface.h"
#include "Kismet/KismetMathLibrary.h"
#include "MotionWarpingComponent.h"
#include "HUD/PanLingOverlay.h"

UCombatComponent::UCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UCombatComponent::BeginPlay()
{
	Super::BeginPlay();

	OwnerCharacter = Cast<APanLingCharacter>(GetOwner());
	if (!OwnerCharacter)
	{
		return;
	}

	// 锁定检测球挂在角色身上，半径由组件配置
	if (USphereComponent* LockSphere = OwnerCharacter->GetLockSphere())
	{
		LockSphere->SetSphereRadius(static_cast<float>(LockDistance));
	}
}

void UCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!OwnerCharacter)
	{
		return;
	}

	UpdateStamina(DeltaTime);
	CheckLockTarget();
	UpdateLockOnCameraView(DeltaTime);
}

void UCombatComponent::Attack()
{
	if (!OwnerCharacter || !CanAttack())
	{
		return;
	}

	UpdateCombatTarget();
	PlayComboAttackMontage();
	OwnerCharacter->SetActionState(EActionState::EAS_Attacking);
}

bool UCombatComponent::CanAttack() const
{
	if (!OwnerCharacter)
	{
		return false;
	}

	const EActionState State = OwnerCharacter->GetActionState();
	const bool bCanStartOrChain =
		State == EActionState::EAS_Unoccupied || State == EActionState::EAS_Attacking;

	return bCanStartOrChain && OwnerCharacter->GetCharacterState() == ECharacterState::ECS_EquippedOneHandedWeapon;
}

void UCombatComponent::PlayComboAttackMontage()
{
	if (!OwnerCharacter)
	{
		return;
	}

	const int32 SectionCount = OwnerCharacter->GetAttackMontageSectionCount();
	if (SectionCount <= 0)
	{
		return;
	}

	ComboSection %= SectionCount;

	if (OwnerCharacter->GetActionState() == EActionState::EAS_Unoccupied)
	{
		OwnerCharacter->PlayAttackMontageSection(ComboSection++);
		return;
	}

	if (bCanCombo)
	{
		bCanCombo = false;
		OwnerCharacter->PlayAttackMontageSection(ComboSection++);
	}
}

void UCombatComponent::AttackEnd()
{
	if (!OwnerCharacter)
	{
		return;
	}

	// 只在攻击状态收招，避免攻击蒙太奇的迟到通知覆盖对话/死亡等状态
	if (OwnerCharacter->GetActionState() == EActionState::EAS_Attacking)
	{
		OwnerCharacter->SetActionState(EActionState::EAS_Unoccupied);
	}

	ComboSection = 0;
}

void UCombatComponent::Dodge()
{
	if (!OwnerCharacter || IsOccupied() || !HasEnoughStamina())
	{
		return;
	}

	OwnerCharacter->PlayDodgeAnimation();
	OwnerCharacter->SetActionState(EActionState::EAS_Dodge);

	// 耐力只由闪避消耗；进度条由 TickComponent 中的 UpdateStamina 统一刷新
	if (UAttributeComponent* Attributes = OwnerCharacter->GetAttributeComponent())
	{
		Attributes->UseStamina(Attributes->GetDodgeCost());
	}
}

void UCombatComponent::DodgeEnd()
{
	// 只在闪避状态收招，避免闪避蒙太奇的迟到通知覆盖对话/死亡等状态
	if (OwnerCharacter && OwnerCharacter->GetActionState() == EActionState::EAS_Dodge)
	{
		OwnerCharacter->SetActionState(EActionState::EAS_Unoccupied);
	}
}

void UCombatComponent::EnableCombo()
{
	bCanCombo = true;
}

void UCombatComponent::DisableCombo()
{
	bCanCombo = false;
	ComboSection = 0;
}

void UCombatComponent::UpdateStamina(float DeltaTime)
{
	UAttributeComponent* Attributes = OwnerCharacter->GetAttributeComponent();
	if (!Attributes)
	{
		return;
	}

	// 闪避期间持续把延迟重置满，离开闪避后才开始倒计时（被受击打断的闪避同样生效）
	if (OwnerCharacter->GetActionState() == EActionState::EAS_Dodge)
	{
		StaminaRegenDelayRemaining = StaminaRegenDelay;
	}
	else if (StaminaRegenDelayRemaining > 0.0)
	{
		StaminaRegenDelayRemaining = FMath::Max(StaminaRegenDelayRemaining - DeltaTime, 0.0);
	}

	// 只有在没有闪避、没有攻击、且闪避结束后的延迟已走完时才回复耐力
	if (CanRegenStamina())
	{
		Attributes->RegenStamina(DeltaTime);
	}

	// 界面刷新不再和“是否正在回复”绑定，扣体力后同样能立刻反映到进度条上
	if (UPanLingOverlay* Overlay = OwnerCharacter->GetPanLingOverlay())
	{
		Overlay->SetStaminaBarPercent(Attributes->GetStaminaPercent());
	}
}

bool UCombatComponent::CanRegenStamina()
{
	UAttributeComponent* Attributes = OwnerCharacter ? OwnerCharacter->GetAttributeComponent() : nullptr;
	if (!Attributes || !Attributes->IsAlive())
	{
		return false;
	}

	const EActionState State = OwnerCharacter->GetActionState();
	if (State == EActionState::EAS_Dodge || State == EActionState::EAS_Attacking)
	{
		return false;
	}

	// 闪避结束后还要等 StaminaRegenDelay（默认 0.75 秒）才开始恢复
	return StaminaRegenDelayRemaining <= 0.0;
}

bool UCombatComponent::HasEnoughStamina() const
{
	const UAttributeComponent* Attributes = OwnerCharacter ? OwnerCharacter->GetAttributeComponent() : nullptr;
	return Attributes && Attributes->GetStamina() >= Attributes->GetDodgeCost();
}

bool UCombatComponent::IsOccupied() const
{
	return !OwnerCharacter || OwnerCharacter->GetActionState() != EActionState::EAS_Unoccupied;
}

void UCombatComponent::ToggleLock()
{
	if (!OwnerCharacter)
	{
		return;
	}

	UpdateCurrentLockTarget();

	if (UCharacterMovementComponent* Movement = OwnerCharacter->GetCharacterMovement())
	{
		Movement->bOrientRotationToMovement = CurrentLockTarget == nullptr;
	}
	OwnerCharacter->bUseControllerRotationYaw = CurrentLockTarget != nullptr;
}

void UCombatComponent::ClearLockOn()
{
	if (!OwnerCharacter)
	{
		return;
	}

	HideLockTargetWidget();
	CurrentLockTarget = nullptr;

	if (UCharacterMovementComponent* Movement = OwnerCharacter->GetCharacterMovement())
	{
		Movement->bOrientRotationToMovement = true;
	}
	OwnerCharacter->bUseControllerRotationYaw = false;
}

TArray<AActor*> UCombatComponent::FindBestLockTargets()
{
	TArray<AActor*> SortedTargets;

	USphereComponent* LockSphere = OwnerCharacter ? OwnerCharacter->GetLockSphere() : nullptr;
	if (!LockSphere)
	{
		return SortedTargets;
	}

	LockSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TArray<AActor*> OverlappingActors;
	LockSphere->GetOverlappingActors(OverlappingActors);

	struct FLockTargetInfo
	{
		AActor* Target;
		double Score;
	};

	TArray<FLockTargetInfo> LockTargets;

	const FVector PlayerForward = OwnerCharacter->GetActorForwardVector();
	const FVector PlayerLocation = OwnerCharacter->GetActorLocation();

	for (AActor* Actor : OverlappingActors)
	{
		ILockInterface* LockInterface = Cast<ILockInterface>(Actor);
		if (!LockInterface || Actor->ActorHasTag("Dead")) continue;

		const FVector TargetLocation = LockInterface->GetLockTargetLocation();
		FVector DirToTarget = (TargetLocation - PlayerLocation);
		const double Distance = DirToTarget.Size();

		if (Distance < 0.1) continue;
		DirToTarget.Normalize();

		const double DotResult = FVector::DotProduct(PlayerForward, DirToTarget);

		if (DotResult >= 0)
		{
			const double Score = DotResult / (Distance * 0.001);
			LockTargets.Add(FLockTargetInfo(Actor, Score));
		}
	}
	LockSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	LockTargets.Sort([](const FLockTargetInfo& A, const FLockTargetInfo& B) {
		return A.Score > B.Score;
	});

	for (const FLockTargetInfo& Info : LockTargets)
	{
		SortedTargets.Add(Info.Target);
	}
	return SortedTargets;
}

void UCombatComponent::UpdateCombatTarget()
{
	if (!OwnerCharacter)
	{
		return;
	}

	const FName DeadTag("Dead");
	AActor* CombatTarget = OwnerCharacter->GetCombatTarget();

	if (CombatTarget && !CombatTarget->ActorHasTag(DeadTag))
	{
		return;
	}

	if (CurrentLockTarget)
	{
		CombatTarget = CurrentLockTarget;
	}
	else
	{
		TArray<AActor*> TrackedTargets = FindBestLockTargets();
		CombatTarget = TrackedTargets.Num() > 0 ? TrackedTargets[0] : nullptr;
	}

	if (CombatTarget && CombatTarget->ActorHasTag(DeadTag))
	{
		CombatTarget = nullptr;
	}

	OwnerCharacter->SetCombatTarget(CombatTarget);

	if (!CombatTarget)
	{
		if (UMotionWarpingComponent* MotionWarping = OwnerCharacter->GetMotionWarpingComponent())
		{
			MotionWarping->RemoveAllWarpTargets();
		}
	}
}

void UCombatComponent::UpdateCurrentLockTarget()
{
	TArray<AActor*> LockTargets = FindBestLockTargets();
	if (LockTargets.Num() == 0)
	{
		HideLockTargetWidget();
		CurrentLockTarget = nullptr;
		return;
	}

	if (!CurrentLockTarget)
	{
		CurrentLockTarget = LockTargets[0];
		ShowLockTargetWidget();
		return;
	}

	int32 CurrentIndex = INDEX_NONE;
	LockTargets.Find(CurrentLockTarget, CurrentIndex);
	if (CurrentIndex != INDEX_NONE)
	{
		if (CurrentIndex == LockTargets.Num() - 1)
		{
			HideLockTargetWidget();
			CurrentLockTarget = nullptr;
		}
		else
		{
			HideLockTargetWidget();
			CurrentLockTarget = LockTargets[CurrentIndex + 1];
			ShowLockTargetWidget();
		}
	}
	else
	{
		CurrentLockTarget = LockTargets[0];
		ShowLockTargetWidget();
	}
}

void UCombatComponent::UpdateLockOnCameraView(float DeltaTime)
{
	if (!OwnerCharacter || !CurrentLockTarget || !OwnerCharacter->GetController())
	{
		return;
	}

	ILockInterface* LockInterface = Cast<ILockInterface>(CurrentLockTarget);
	if (!LockInterface)
	{
		return;
	}

	UCameraComponent* Camera = OwnerCharacter->GetCamera();
	if (!Camera)
	{
		return;
	}

	const FVector CameraLocation = Camera->GetComponentLocation();
	const FVector TargetLocation = LockInterface->GetLockTargetLocation();

	FRotator TargetRotation = UKismetMathLibrary::FindLookAtRotation(CameraLocation, TargetLocation);

	TargetRotation.Pitch -= 8.f;
	TargetRotation.Roll = 0.f;

	FRotator CurrentControlRotation = OwnerCharacter->GetControlRotation();

	const float InterpSpeed = 7.f;
	FRotator NewControlRotation = FMath::RInterpTo(CurrentControlRotation, TargetRotation, DeltaTime, InterpSpeed);

	OwnerCharacter->GetController()->SetControlRotation(NewControlRotation);
}

void UCombatComponent::CheckLockTarget()
{
	if (!OwnerCharacter || !CurrentLockTarget)
	{
		return;
	}

	bool bShouldUnlock = false;

	if (CurrentLockTarget->ActorHasTag(FName("Dead")))
	{
		bShouldUnlock = true;
	}
	else
	{
		const double DistanceToTarget = FVector::Distance(OwnerCharacter->GetActorLocation(), CurrentLockTarget->GetActorLocation());
		if (DistanceToTarget > MaxLockBreakDistance)
		{
			bShouldUnlock = true;
		}
	}

	FHitResult HitResult;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(OwnerCharacter);
	QueryParams.AddIgnoredActor(CurrentLockTarget);

	bool bHit = GetWorld()->LineTraceSingleByChannel(
		HitResult,
		OwnerCharacter->GetActorLocation() + FVector(0, 0, 60),
		CurrentLockTarget->GetActorLocation(),
		ECollisionChannel::ECC_Visibility,
		QueryParams
	);
	if (bHit)
	{
		bShouldUnlock = true;
	}

	if (bShouldUnlock)
	{
		HideLockTargetWidget();
		CurrentLockTarget = nullptr;

		if (UCharacterMovementComponent* Movement = OwnerCharacter->GetCharacterMovement())
		{
			Movement->bOrientRotationToMovement = true;
		}
		OwnerCharacter->bUseControllerRotationYaw = false;

		// 与原逻辑保持一致：只有战斗目标为空时才清掉 MotionWarping 目标
		if (OwnerCharacter->GetCombatTarget() == nullptr)
		{
			OwnerCharacter->SetCombatTarget(nullptr);
			if (UMotionWarpingComponent* MotionWarping = OwnerCharacter->GetMotionWarpingComponent())
			{
				MotionWarping->RemoveAllWarpTargets();
			}
		}
	}
}

void UCombatComponent::ShowLockTargetWidget()
{
	if (!CurrentLockTarget)
	{
		return;
	}

	if (ILockInterface* LockInterface = Cast<ILockInterface>(CurrentLockTarget))
	{
		LockInterface->ShowLockedWidget();
	}
}

void UCombatComponent::HideLockTargetWidget()
{
	if (!CurrentLockTarget)
	{
		return;
	}

	if (ILockInterface* LockInterface = Cast<ILockInterface>(CurrentLockTarget))
	{
		LockInterface->HideLockedWidget();
	}
}
