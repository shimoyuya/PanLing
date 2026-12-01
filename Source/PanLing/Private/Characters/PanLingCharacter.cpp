// Fill out your copyright notice in the Description page of Project Settings.


#include "Characters/PanLingCharacter.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/AttributeComponent.h"
#include "Components/SphereComponent.h"
#include "MotionWarpingComponent.h"
#include "Components/InventoryComponent.h"
#include "Items/Weapons/Weapon.h"
#include "Animation/AnimMontage.h"
#include "Interfaces/LockInterface.h"
#include "HUD/PanLingHUD.h"
#include "HUD/PanLingOverlay.h"
#include "NPC/DialogueData.h"
#include "NPC/BaseNPC.h"
#include "HUD/DialogueWidget.h"
#include "Kismet/KismetMathLibrary.h"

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
	Sphere->SetSphereRadius(LockDistance);

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(GetRootComponent());
	SpringArm->TargetArmLength = 300;
	SpringArm->bUsePawnControlRotation = true;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm);
}

void APanLingCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (Attributes && PanLingOverlay)
	{
		Attributes->RegenStamina(DeltaTime);
		PanLingOverlay->SetStaminaBarPercent(Attributes->GetStaminaPercent());
	}

	CheckLockTarget();
	UpdateLockOnCameraView(DeltaTime);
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
	if (!CanAttack()) return;

	UpdateCombatTarget();
	PlayAttackMontage();
	ActionState = EActionState::EAS_Attacking;
}

void APanLingCharacter::Dodge()
{
	if (IsOccupied() || !HasEnoughStamina()) return;

	PlayDodgeMontage();
	ActionState = EActionState::EAS_Dodge;

	if (Attributes && PanLingOverlay)
	{
		Attributes->UseStamina(Attributes->GetDodgeCost());
		PanLingOverlay->SetStaminaBarPercent(Attributes->GetStaminaPercent());
	}
}

void APanLingCharacter::Lock()
{
	UpdateCurrentLockTarget();
	if (CurrentLockTarget)
	{
		GetCharacterMovement()->bOrientRotationToMovement = false;
		bUseControllerRotationYaw = true;
		return;
	}
	GetCharacterMovement()->bOrientRotationToMovement = true;
	bUseControllerRotationYaw = false;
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

void APanLingCharacter::BeginPlay()
{
	Super::BeginPlay();

	Tags.Add(FName("EngageableTarget"));
	InitializeHUD();
}

void APanLingCharacter::AttackEnd()
{
	ActionState = EActionState::EAS_Unoccupied;
	ComboSection = 0;
}

void APanLingCharacter::DodgeEnd()
{
	Super::DodgeEnd();
	ActionState = EActionState::EAS_Unoccupied;
}

bool APanLingCharacter::CanAttack()
{
	return (ActionState == EActionState::EAS_Unoccupied || ActionState == EActionState::EAS_Attacking) && 
		CharacterState == ECharacterState::ECS_EquippedOneHandedWeapon;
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

int32 APanLingCharacter::PlayAttackMontage()
{
	PlayComboAttackMontage(AttackMontage, AttackMontageSections);
	return ComboSection;
}

void APanLingCharacter::PlayComboAttackMontage(UAnimMontage* Montage, const TArray<FName>& SectionName)
{
	ComboSection %= SectionName.Num();
	if (IsUnoccupied())
	{
		PlayMontageSection(Montage, SectionName[ComboSection++]);
		return ;
	}

	if (bCanCombo)
	{
		bCanCombo = false;
		PlayMontageSection(Montage, SectionName[ComboSection++]);
	}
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

bool APanLingCharacter::HasEnoughStamina()
{
	return Attributes && Attributes->GetStamina() > Attributes->GetDodgeCost();
}

bool APanLingCharacter::IsOccupied()
{
	return ActionState != EActionState::EAS_Unoccupied;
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
	bCanCombo = true;
}

void APanLingCharacter::DisableCombo()
{
	bCanCombo = false;
	ComboSection = 0;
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

TArray<AActor*> APanLingCharacter::FindBestLockTargets()
{
	TArray<AActor*> SortedTargets;
	if (!Sphere) return SortedTargets;

	Sphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TArray<AActor*> OverlappingActors;
	Sphere->GetOverlappingActors(OverlappingActors);

	struct FLockTargetInfo
	{
		AActor* Target;
		double Score;
	};
	
	TArray<FLockTargetInfo> LockTargets;

	const FVector PlayerForward = GetActorForwardVector();
	const FVector PlayerLocation = GetActorLocation();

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
	Sphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	LockTargets.Sort([](const FLockTargetInfo& A, const FLockTargetInfo& B) {
		return A.Score > B.Score;
	});

	for (const FLockTargetInfo& Info : LockTargets)
	{
		SortedTargets.Add(Info.Target);
	}
	return SortedTargets;
}

void APanLingCharacter::UpdateCombatTarget()
{
	if (CombatTarget && !CombatTarget->ActorHasTag(FName("Dead")))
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
		if (TrackedTargets.Num() > 0)
		{
			CombatTarget = TrackedTargets[0];
		}
		else
		{
			CombatTarget = nullptr;
		}
	}
	if (CombatTarget && CombatTarget->ActorHasTag(FName("Dead")))
	{
		CombatTarget = nullptr;
	}
	if (!CombatTarget && MotionWarping)
	{
		MotionWarping->RemoveAllWarpTargets();
	}
}

void APanLingCharacter::UpdateCurrentLockTarget()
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

void APanLingCharacter::UpdateLockOnCameraView(float DeltaTime)
{
	if (!CurrentLockTarget || !GetController()) return;

	ILockInterface* LockInterface = Cast<ILockInterface>(CurrentLockTarget);
	if (!LockInterface) return;

	const FVector CameraLocation = Camera->GetComponentLocation();
	const FVector TargetLocation = LockInterface->GetLockTargetLocation();

	FRotator TargetRotation = UKismetMathLibrary::FindLookAtRotation(CameraLocation, TargetLocation);

	TargetRotation.Pitch -= 8.f;
	TargetRotation.Roll = 0.f;

	FRotator CurrentControlRotation = GetControlRotation();

	const float InterpSpeed = 7.f;
	FRotator NewControlRotation = FMath::RInterpTo(CurrentControlRotation, TargetRotation, DeltaTime, InterpSpeed);

	GetController()->SetControlRotation(NewControlRotation);
}

void APanLingCharacter::CheckLockTarget()
{
	if (!CurrentLockTarget) return;

	bool bShouldUnlock = false;

	if (CurrentLockTarget->ActorHasTag(FName("Dead")))
	{
		bShouldUnlock = true;
	}
	else
	{
		const double DistanceToTarget = FVector::Distance(GetActorLocation(), CurrentLockTarget->GetActorLocation());
		if (DistanceToTarget > MaxLockBreakDistance)
		{
			bShouldUnlock = true;
		}
	}

	FHitResult HitResult;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);
	QueryParams.AddIgnoredActor(CurrentLockTarget);

	bool bHit = GetWorld()->LineTraceSingleByChannel(
		HitResult,
		GetActorLocation() + FVector(0, 0, 60),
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

		if (GetCharacterMovement())
		{
			GetCharacterMovement()->bOrientRotationToMovement = true;
		}
		bUseControllerRotationYaw = false;

		if (CombatTarget == CurrentLockTarget && MotionWarping)
		{
			CombatTarget = nullptr;
			MotionWarping->RemoveAllWarpTargets();
		}
	}
}

void APanLingCharacter::ShowLockTargetWidget()
{
	if (CurrentLockTarget)
	{
		ILockInterface* LockInterface = Cast<ILockInterface>(CurrentLockTarget);
		if (LockInterface)
		{
			LockInterface->ShowLockedWidget();
		}
	}
}

void APanLingCharacter::HideLockTargetWidget()
{
	if (CurrentLockTarget)
	{
		ILockInterface* LockInterface = Cast<ILockInterface>(CurrentLockTarget);
		if (LockInterface)
		{
			LockInterface->HideLockedWidget();
		}
	}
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