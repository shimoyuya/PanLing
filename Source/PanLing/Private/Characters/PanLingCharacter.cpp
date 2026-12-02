// Fill out your copyright notice in the Description page of Project Settings.


#include "Characters/PanLingCharacter.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/AttributeComponent.h"
#include "Components/SphereComponent.h"
#include "Components/CombatComponent.h"
#include "Components/InventoryComponent.h"
#include "Items/Weapons/Weapon.h"
#include "Animation/AnimMontage.h"
#include "HUD/PanLingHUD.h"
#include "HUD/PanLingOverlay.h"
#include "NPC/DialogueData.h"
#include "NPC/BaseNPC.h"
#include "HUD/DialogueWidget.h"
#include "Game/PanLingPlayerController.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/GameModeBase.h"
#include "Subsystems/PLGYQuestSubsystem.h"

APanLingCharacter::APanLingCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	bUseControllerRotationYaw = false;

	GetCharacterMovement()->bOrientRotationToMovement = true;

	GetMesh()->SetCollisionObjectType(ECollisionChannel::ECC_WorldDynamic);
	GetMesh()->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility, ECollisionResponse::ECR_Block);
	GetMesh()->SetCollisionResponseToChannel(ECollisionChannel::ECC_WorldDynamic, ECollisionResponse::ECR_Overlap);
	GetMesh()->SetGenerateOverlapEvents(true);

	Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	Sphere->SetupAttachment(GetRootComponent());
	Sphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sphere->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Overlap);
	Sphere->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Ignore);
	// 实际锁定半径由战斗组件在 BeginPlay 时用 LockDistance 覆盖
	Sphere->SetSphereRadius(1000.f);

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(GetRootComponent());
	SpringArm->TargetArmLength = 300;
	SpringArm->bUsePawnControlRotation = true;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm);

	CombatComponent = CreateDefaultSubobject<UCombatComponent>(TEXT("CombatComponent"));
}

void APanLingCharacter::Jump()
{
	if (IsUnoccupied())
	{
		Super::Jump();
	}
}

void APanLingCharacter::EKeyPressed()
{
	if (IsDead())
	{
		return;
	}

	AWeapon* OverlapingWeapon = Cast<AWeapon>(OverlappingItem);
	if (OverlapingWeapon)
	{
		if (EquippedWeapon)
		{
			EquippedWeapon->Destroy();
		}
		EquipWeapon(OverlapingWeapon);
	}
	else
	{
		if (CanDisarm())
		{
			Disarm();
		}
		else if (CanArm())
		{
			Arm();
		}
	}
}

void APanLingCharacter::Attack()
{
	if (CombatComponent)
	{
		CombatComponent->Attack();
	}
}

void APanLingCharacter::Dodge()
{
	if (CombatComponent)
	{
		CombatComponent->Dodge();
	}
}

void APanLingCharacter::Lock()
{
	if (IsDead())
	{
		return;
	}

	if (CombatComponent)
	{
		CombatComponent->ToggleLock();
	}
}

void APanLingCharacter::FKeyPressed()
{
	if (IsDead())
	{
		return;
	}

	if (IsDialogueActive())
	{
		AdvanceDialogue();
		return;
	}

	if (IsValid(OverlappingNPC))
	{
		// 只有在空闲状态才能开始对话，避免攻击/闪避的动画通知把对话状态冲掉
		if (IsUnoccupied())
		{
			StartDialogue();
		}
		return;
	}

	if (OverlappingItem)
	{
		// 空手拾取武器时直接装备；已经持有武器则收进背包
		AWeapon* PickupWeapon = Cast<AWeapon>(OverlappingItem);
		if (PickupWeapon && !EquippedWeapon)
		{
			EquipWeapon(PickupWeapon);
			return;
		}

		if (Inventory)
		{
			Inventory->AddItem(OverlappingItem->GetItemID(), OverlappingItem->GetItemQuantity());
			OverlappingItem->Destroy();
			OverlappingItem = nullptr;
		}
	}
}

float APanLingCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	HandleDamage(DamageAmount);
	SetHUDHealth();
	CombatTarget = EventInstigator->GetPawn();
	return DamageAmount;
}

void APanLingCharacter::SetHUDHealth()
{
	if (PanLingOverlay && Attributes)
	{
		PanLingOverlay->SetHealthBarPercent(Attributes->GetHealthPercent());
	}
}

void APanLingCharacter::GetHit_Implementation(const FVector& ImpactPoint, AActor* Hitter)
{
	// 对话中受击：先结束对话，避免对话框与动作状态脱节
	if (IsDialogueActive())
	{
		EndDialogue();
	}

	Super::GetHit_Implementation(ImpactPoint, Hitter);
	SetWeaponCollisionEnabled(ECollisionEnabled::NoCollision);
	if (IsAlive())
	{
		ActionState = EActionState::EAS_HitReaction;
		CharacterState = ECharacterState::ECS_EquippedOneHandedWeapon;
	}
}

void APanLingCharacter::SetOverlappingItem(AItem* Item)
{
	OverlappingItem = Item;
}

void APanLingCharacter::Interact(ABaseNPC* NPC)
{
	if (NPC)
	{
		OverlappingNPC = NPC;
	}
}

void APanLingCharacter::InteractEnd(ABaseNPC* NPC)
{
	if (OverlappingNPC == NPC)
	{
		OverlappingNPC = nullptr;
	}

	// 只有离开的 NPC 正是当前对话对象时才结束对话，避免误关另一个 NPC 的对话
	if (IsDialogueActive() && DialogueWidget && DialogueWidget->GetCurrentNPC() == NPC)
	{
		EndDialogue();
	}
}

void APanLingCharacter::EquipWeapon(AWeapon* Weapon)
{
	if (!Weapon)
	{
		return;
	}

	Weapon->Equip(GetMesh(), FName("WeaponSocket"), this, this);
	CharacterState = ECharacterState::ECS_EquippedOneHandedWeapon;
	OverlappingItem = nullptr;
	// 走 SetEquippedWeapon 以便通知背包 UI 刷新“已装备武器”槽位
	SetEquippedWeapon(Weapon);
}

void APanLingCharacter::AdvanceDialogue()
{
	if (!DialogueWidget || !IsDialogueActive())
	{
		return;
	}

	if (!DialogueWidget->ContinueDialogue())
	{
		EndDialogue();
	}
}

int32 APanLingCharacter::GetAttackMontageSectionCount() const
{
	return AttackMontageSections.Num();
}

void APanLingCharacter::PlayAttackMontageSection(int32 SectionIndex)
{
	if (!AttackMontage || !AttackMontageSections.IsValidIndex(SectionIndex))
	{
		return;
	}

	PlayMontageSection(AttackMontage, AttackMontageSections[SectionIndex]);
}

void APanLingCharacter::PlayDodgeAnimation()
{
	PlayDodgeMontage();
}

void APanLingCharacter::BeginPlay()
{
	Super::BeginPlay();

	Tags.Add(FName("EngageableTarget"));
	InitializeHUD();
}

void APanLingCharacter::AttackEnd()
{
	if (CombatComponent)
	{
		CombatComponent->AttackEnd();
	}
}

void APanLingCharacter::DodgeEnd()
{
	Super::DodgeEnd();

	if (CombatComponent)
	{
		CombatComponent->DodgeEnd();
	}
}

bool APanLingCharacter::CanAttack()
{
	return CombatComponent && CombatComponent->CanAttack();
}

bool APanLingCharacter::CanDisarm()
{
	return ActionState == EActionState::EAS_Unoccupied &&
		CharacterState != ECharacterState::ECS_Unequipped;
}

bool APanLingCharacter::CanArm()
{
	return ActionState == EActionState::EAS_Unoccupied &&
		CharacterState == ECharacterState::ECS_Unequipped &&
		EquippedWeapon;
}

void APanLingCharacter::Disarm()
{
	PlayEquipMontage(FName("Unequip"));
	CharacterState = ECharacterState::ECS_Unequipped;
	ActionState = EActionState::EAS_EquippingWeapon;
}

void APanLingCharacter::Arm()
{
	PlayEquipMontage(FName("Equip"));
	CharacterState = ECharacterState::ECS_EquippedOneHandedWeapon;
	ActionState = EActionState::EAS_EquippingWeapon;
}

void APanLingCharacter::AttachWeaponToBack()
{
	if (EquippedWeapon)
	{
		EquippedWeapon->AttachMeshToSocket(GetMesh(), FName("SpineSocket"));
	}
}

void APanLingCharacter::AttachWeaponToHand()
{
	if (EquippedWeapon)
	{
		EquippedWeapon->AttachMeshToSocket(GetMesh(), FName("WeaponSocket"));
	}
}

void APanLingCharacter::PlayEquipMontage(const FName& SectionName)
{
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance && EquipMontage)
	{
		AnimInstance->Montage_Play(EquipMontage);
		AnimInstance->Montage_JumpToSection(SectionName, EquipMontage);
	}
}

void APanLingCharacter::Respawn()
{
	// 清理死亡状态：标签、动作状态、锁定与连段
	Tags.Remove(FName("Dead"));
	ActionState = EActionState::EAS_Unoccupied;

	if (CombatComponent)
	{
		CombatComponent->ClearLockOn();
		CombatComponent->DisableCombo();
	}

	// 恢复移动与碰撞（Death 时被 DisableMovement/DisableCapsule/DisableMeshCollision 关掉）
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->SetMovementMode(MOVE_Walking);
	}

	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}

	if (GetMesh())
	{
		GetMesh()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);

		if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
		{
			AnimInstance->StopAllMontages(0.1f);
		}
	}

	// 属性回满并刷新 HUD
	if (Attributes)
	{
		Attributes->ResetAttributes();
	}
	SetHUDHealth();

	if (PanLingOverlay && Attributes)
	{
		PanLingOverlay->SetStaminaBarPercent(Attributes->GetStaminaPercent());
	}

	// 回到 PlayerStart
	if (AController* OwnerController = GetController())
	{
		if (AGameModeBase* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode() : nullptr)
		{
			if (AActor* PlayerStart = GameMode->FindPlayerStart(OwnerController))
			{
				SetActorLocationAndRotation(
					PlayerStart->GetActorLocation(),
					PlayerStart->GetActorRotation(),
					false,
					nullptr,
					ETeleportType::TeleportPhysics);

				if (APlayerController* PC = Cast<APlayerController>(OwnerController))
				{
					PC->SetControlRotation(PlayerStart->GetActorRotation());
				}
			}
		}
	}
}

void APanLingCharacter::Die_Implementation()
{
	// 死亡时先关闭对话，避免对话框留在屏幕上
	if (IsDialogueActive())
	{
		EndDialogue();
	}

	Super::Die_Implementation();

	ActionState = EActionState::EAS_Dead;

	// 停止移动与锁定，避免尸体继续滑动或相机吸附目标
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->DisableMovement();
	}

	if (CombatComponent)
	{
		CombatComponent->ClearLockOn();
	}

	// 死亡流程：关闭 UI、锁定输入、显示死亡界面
	if (APanLingPlayerController* PC = Cast<APanLingPlayerController>(GetController()))
	{
		PC->HandlePlayerDeath();
	}
}

void APanLingCharacter::FinishEquipping()
{
	// 只从换装状态恢复，避免迟到的动画通知覆盖对话/死亡等状态
	if (ActionState == EActionState::EAS_EquippingWeapon)
	{
		ActionState = EActionState::EAS_Unoccupied;
	}
}

void APanLingCharacter::HitReactEnd()
{
	// 只从受击状态恢复，避免迟到的动画通知覆盖对话/死亡等状态
	if (ActionState == EActionState::EAS_HitReaction)
	{
		ActionState = EActionState::EAS_Unoccupied;
	}
}

void APanLingCharacter::EnableCombo()
{
	if (CombatComponent)
	{
		CombatComponent->EnableCombo();
	}
}

void APanLingCharacter::DisableCombo()
{
	if (CombatComponent)
	{
		CombatComponent->DisableCombo();
	}
}

bool APanLingCharacter::IsUnoccupied()
{
	return ActionState == EActionState::EAS_Unoccupied;
}

void APanLingCharacter::InitializeHUD()
{
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (PlayerController)
	{
		APanLingHUD* PanLingHUD = Cast<APanLingHUD>(PlayerController->GetHUD());
		if (PanLingHUD)
		{
			PanLingOverlay = PanLingHUD->GetPanLingOverlay();
			if (PanLingOverlay)
			{
				PanLingOverlay->SetHealthBarPercent(Attributes->GetHealthPercent());
				PanLingOverlay->SetStaminaBarPercent(Attributes->GetStaminaPercent());
			}
			DialogueWidget = PanLingHUD->GetDialogueWidget();
		}
	}
}

AActor* APanLingCharacter::GetLockTarget() const
{
	return CombatComponent ? CombatComponent->GetLockTarget() : nullptr;
}

void APanLingCharacter::StartDialogue()
{
	if (!IsValid(OverlappingNPC) || !DialogueWidget || !IsUnoccupied())
	{
		return;
	}

	// 只有对话数据真正开始后才切换状态与输入模式
	if (!DialogueWidget->StartDialogue(OverlappingNPC))
	{
		return;
	}

	ActionState = EActionState::EAS_Dialogue;
	OverlappingNPC->PlayDialoguekMontage();

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->bShowMouseCursor = true;
		FInputModeGameAndUI InputMode;
		InputMode.SetWidgetToFocus(DialogueWidget->TakeWidget());
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PC->SetInputMode(InputMode);
	}
}

void APanLingCharacter::EndDialogue()
{
	// 先记住正在对话的 NPC：OverlappingNPC 可能已经被离开交互范围的事件清空
	ABaseNPC* DialogueNPC = DialogueWidget ? DialogueWidget->GetCurrentNPC() : nullptr;

	if (DialogueWidget)
	{
		DialogueWidget->EndDialogue();
	}

	if (IsValid(DialogueNPC))
	{
		DialogueNPC->StopDialoguekMontage();
	}

	// 只有确实处于对话状态时才恢复动作与输入，避免覆盖攻击/死亡等状态
	if (ActionState != EActionState::EAS_Dialogue)
	{
		return;
	}

	ActionState = EActionState::EAS_Unoccupied;

	// 任务系统：对话结束上报；NPC 配置了“对话结束开始任务”时先开始任务
	if (IsValid(DialogueNPC))
	{
		if (UPLGYQuestSubsystem* QuestSubsystem = UPLGYQuestSubsystem::Get(this))
		{
			const FName QuestToStart = DialogueNPC->GetStartQuestOnDialogueEnd();
			if (!QuestToStart.IsNone())
			{
				QuestSubsystem->StartQuest(QuestToStart);
			}

			QuestSubsystem->NotifyDialogueFinished(DialogueNPC->GetNPCID());
		}
	}

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->bShowMouseCursor = false;
		FInputModeGameOnly InputMode;
		PC->SetInputMode(InputMode);
	}
}
