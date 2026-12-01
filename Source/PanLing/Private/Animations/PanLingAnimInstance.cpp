// Fill out your copyright notice in the Description page of Project Settings.


#include "Animations/PanLingAnimInstance.h"
#include "Characters/PanLingCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetMathLibrary.h"

void UPanLingAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	PanLingCharacter = Cast<APanLingCharacter>(TryGetPawnOwner());

	if (PanLingCharacter)
	{
		PanLingCharacterMovement = PanLingCharacter->GetCharacterMovement();
	}
}

void UPanLingAnimInstance::NativeUpdateAnimation(float DeltaTime)
{
	Super::NativeUpdateAnimation(DeltaTime);

	if (PanLingCharacterMovement)
	{
		GroundSpeed = UKismetMathLibrary::VSizeXY(PanLingCharacterMovement->Velocity);
		isFalling = PanLingCharacterMovement->IsFalling();
		CharacterState = PanLingCharacter->GetCharacterState();
		ActionState = PanLingCharacter->GetActionState();
		DeathPose = PanLingCharacter->GetDeathPose();
		if (GroundSpeed > 0.1f)
		{
			const FRotator BaseRotation = PanLingCharacter->GetActorRotation();
			const FVector CurrentVelocity = PanLingCharacterMovement->Velocity;
			Direction = CalculateDirection(CurrentVelocity, BaseRotation);
		}
		else
		{
			Direction = 0.0f;
		}
	}
}
