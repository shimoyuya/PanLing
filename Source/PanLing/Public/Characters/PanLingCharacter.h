// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BaseCharacter.h"
#include "CharacterTypes.h"
#include "Interfaces/PickupInterface.h"
#include "Interfaces/InteractInterface.h"
#include "PanLingCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class USphereComponent;
class AItem;
class UAnimMontage;
class UPanLingOverlay;
class ABaseNPC;
class UDialogueWidget;
class UCombatComponent;

UCLASS()
class PANLING_API APanLingCharacter : public ABaseCharacter, public IPickupInterface, public IInteractInterface
{
	GENERATED_BODY()

public:
	APanLingCharacter();
	virtual void Jump() override;
	void EKeyPressed();
	virtual void Attack() override;
	void Dodge();
	void Lock();
	void FKeyPressed();

	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;
	void SetHUDHealth();
	virtual void GetHit_Implementation(const FVector& ImpactPoint, AActor* Hitter) override;
	virtual void SetOverlappingItem(AItem* Item) override;
	virtual void Interact(ABaseNPC* NPC) override;
	virtual void InteractEnd(ABaseNPC* NPC) override;
	void EquipWeapon(AWeapon* Weapon);
	void AdvanceDialogue();

	/** 死亡界面点击重生：恢复属性/碰撞/状态并传送回 PlayerStart */
	void Respawn();

	/** 战斗与锁敌组件（攻击、连段、闪避、体力、锁定） */
	FORCEINLINE UCombatComponent* GetCombatComponent() const { return CombatComponent; }

	/** 战斗组件驱动角色所需的能力 */
	void SetActionState(EActionState NewState) { ActionState = NewState; }
	int32 GetAttackMontageSectionCount() const;
	void PlayAttackMontageSection(int32 SectionIndex);
	void PlayDodgeAnimation();
	FORCEINLINE USphereComponent* GetLockSphere() const { return Sphere; }
	FORCEINLINE UCameraComponent* GetCamera() const { return Camera; }
	FORCEINLINE UPanLingOverlay* GetPanLingOverlay() const { return PanLingOverlay; }

	/** 当前锁定目标（由战斗组件维护） */
	AActor* GetLockTarget() const;

protected:
	virtual void BeginPlay() override;

	/** Combat */
	virtual void AttackEnd() override;
	virtual void DodgeEnd() override;
	virtual bool CanAttack() override;
	bool CanDisarm();
	bool CanArm();
	void Disarm();
	void Arm();
	void PlayEquipMontage(const FName& SectionName);
	virtual void Die_Implementation() override;
	bool IsUnoccupied();

	UFUNCTION(BlueprintCallable)
	void AttachWeaponToBack();

	UFUNCTION(BlueprintCallable)
	void AttachWeaponToHand();

	UFUNCTION(BlueprintCallable)
	void FinishEquipping();

	UFUNCTION(BlueprintCallable)
	void HitReactEnd();

	UFUNCTION(BlueprintCallable)
	void EnableCombo();

	UFUNCTION(BlueprintCallable)
	void DisableCombo();

private:
	void InitializeHUD();

	void StartDialogue();
	void EndDialogue();

	/** Character Components */
	UPROPERTY(VisibleAnywhere)
	USpringArmComponent* SpringArm;

	UPROPERTY(VisibleAnywhere)
	UCameraComponent* Camera;

	UPROPERTY(VisibleAnywhere)
	USphereComponent* Sphere;

	/** 战斗与锁敌逻辑所在的组件 */
	UPROPERTY(VisibleAnywhere, Category = "Combat")
	UCombatComponent* CombatComponent;

	UPROPERTY(VisibleInstanceOnly)
	AItem* OverlappingItem;

	UPROPERTY(VisibleInstanceOnly)
	ABaseNPC* OverlappingNPC;

	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	UAnimMontage* EquipMontage;

	ECharacterState CharacterState = ECharacterState::ECS_Unequipped;

	UPROPERTY(BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	EActionState ActionState = EActionState::EAS_Unoccupied;

	UPROPERTY()
	UPanLingOverlay* PanLingOverlay;

	UPROPERTY()
	UDialogueWidget* DialogueWidget;

public:
	bool IsDialogueActive() const { return ActionState == EActionState::EAS_Dialogue; }
	FORCEINLINE bool IsDead() const { return ActionState == EActionState::EAS_Dead; }
	FORCEINLINE ECharacterState GetCharacterState() const { return CharacterState; }
	FORCEINLINE EActionState GetActionState() const { return ActionState; }
	FORCEINLINE ABaseNPC* GetOverlappingNPC() const { return OverlappingNPC; }
};
