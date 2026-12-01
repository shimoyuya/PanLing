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
class AItem;
class UAnimMontage;
class UPanLingOverlay;
class ABaseNPC;
class UDialogueWidget;

UCLASS()
class PANLING_API APanLingCharacter : public ABaseCharacter, public IPickupInterface, public IInteractInterface
{
	GENERATED_BODY()

public:
	APanLingCharacter();
	virtual void Tick(float DeltaTime) override;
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
	void EquipWeapon(AWeapon* Weapon);
	void AdvanceDialogue();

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
	virtual int32 PlayAttackMontage() override;
	void PlayComboAttackMontage(UAnimMontage* AttackMontage, const TArray<FName> &SectionName);
	void PlayEquipMontage(const FName& SectionName);
	virtual void Die_Implementation() override;
	bool HasEnoughStamina();
	bool IsOccupied();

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
	bool IsUnoccupied();
	void InitializeHUD();
	TArray<AActor*> FindBestLockTargets();
	void UpdateCombatTarget();
	void UpdateCurrentLockTarget();
	void UpdateLockOnCameraView(float DeltaTime);
	void CheckLockTarget();
	void ShowLockTargetWidget();
	void HideLockTargetWidget();

	void StartDialogue();
	void EndDialogue();

	/** Character Components */
	UPROPERTY(VisibleAnywhere)
	USpringArmComponent* SpringArm;

	UPROPERTY(VisibleAnywhere)
	UCameraComponent* Camera;

	UPROPERTY(VisibleAnywhere)
	class USphereComponent* Sphere;

	UPROPERTY(VisibleAnywhere)
	AActor* CurrentLockTarget;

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

	UPROPERTY(EditAnywhere, Category = "Combat")
	double LockDistance = 1000.f;

	UPROPERTY(EditAnywhere, Category = "Combat")
	double MaxLockBreakDistance = 1250.0;

	bool bCanCombo = false;
	int32 ComboSection = 0;

public:
	bool IsDialogueActive() const { return ActionState == EActionState::EAS_Dialogue; }
	FORCEINLINE ECharacterState GetCharacterState() const { return CharacterState; }
	FORCEINLINE EActionState GetActionState() const { return ActionState; }
	FORCEINLINE AActor* GetLockTarget() const { return CurrentLockTarget; }
	FORCEINLINE ABaseNPC* GetOverlappingNPC() const { return OverlappingNPC; }
};
