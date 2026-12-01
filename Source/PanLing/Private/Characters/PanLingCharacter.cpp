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
	if (CombatComponent)
	{
		CombatComponent->ToggleLock();
	}
}

void APanLingCharacter::FKeyPressed()
{
	if (IsDialogueActive())
	{
		AdvanceDialogue();
		return;
	}

	if (OverlappingNPC)
	{
		StartDialogue();
		OverlappingNPC->PlayDialoguekMontage();
		return;
	}

	if (OverlappingItem && Inventory)
	{
		Inventory->AddItem(OverlappingItem->GetItemID(), OverlappingItem->GetItemQuantity());
		OverlappingItem->Destroy();
		OverlappingItem = nullptr;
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
	OverlappingNPC = NPC;
	if (!NPC && IsDialogueActive())
	{
		EndDialogue();
	}
}

void APanLingCharacter::EquipWeapon(AWeapon* Weapon)
{
	Weapon->Equip(GetMesh(), FName("WeaponSocket"), this, this);
	CharacterState = ECharacterState::ECS_EquippedOneHandedWeapon;
	OverlappingItem = nullptr;
	EquippedWeapon = Weapon;
}

void APanLingCharacter::AdvanceDialogue()
{
	if (!DialogueWidget) return;

	bool bHasMore = DialogueWidget->ContinueDialogue();
	if (!bHasMore)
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

void APanLingCharacter::Die_Implementation()
{
	Super::Die_Implementation();

	ActionState = EActionState::EAS_Dead;
}

void APanLingCharacter::FinishEquipping()
{
	ActionState = EActionState::EAS_Unoccupied;
}

void APanLingCharacter::HitReactEnd()
{
	ActionState = EActionState::EAS_Unoccupied;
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
	if (!OverlappingNPC || !DialogueWidget) return;

	ActionState = EActionState::EAS_Dialogue;
	DialogueWidget->StartDialogue(OverlappingNPC);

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
	if (DialogueWidget)
	{
		DialogueWidget->EndDialogue();
		OverlappingNPC->StopDialoguekMontage();
	}
	ActionState = EActionState::EAS_Unoccupied;

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->bShowMouseCursor = false;
		FInputModeGameOnly InputMode;
		PC->SetInputMode(InputMode);
	}
}
