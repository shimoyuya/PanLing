// Fill out your copyright notice in the Description page of Project Settings.


#include "Game/PanLingPlayerController.h"
#include "Characters/PanLingCharacter.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "HUD/PanLingHUD.h"
#include "HUD/InventoryWidget.h"
#include "Components/InventoryComponent.h"

void APanLingPlayerController::BeginPlay()
{
	Super::BeginPlay();

	PanLingCharacter = Cast<APanLingCharacter>(GetPawn());
	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	check(Subsystem);
	if (PanLingContext)
	{
		Subsystem->AddMappingContext(PanLingContext, 0);
	}
}

void APanLingPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (UEnhancedInputComponent* EnhancedInputComponent = CastChecked<UEnhancedInputComponent>(InputComponent))
	{
		if (MoveAction) {
			EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &APanLingPlayerController::Move);
		}
		if (LookAction) {
			EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &APanLingPlayerController::Look);
		}
		if (JumpAction) {
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &APanLingPlayerController::Jump);
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &APanLingPlayerController::StopJumping);
		}
		if (EkeyAction)
		{
			EnhancedInputComponent->BindAction(EkeyAction, ETriggerEvent::Started, this, &APanLingPlayerController::EKeyPressed);
		}
		if (AttackAction)
		{
			EnhancedInputComponent->BindAction(AttackAction, ETriggerEvent::Started, this, &APanLingPlayerController::Attack);
		}
		if (DodgeAction)
		{
			EnhancedInputComponent->BindAction(DodgeAction, ETriggerEvent::Triggered, this, &APanLingPlayerController::Dodge);
		}
		if (LockAction)
		{
			EnhancedInputComponent->BindAction(LockAction, ETriggerEvent::Started, this, &APanLingPlayerController::Lock);
		}
		if (FkeyAction)
		{
			EnhancedInputComponent->BindAction(FkeyAction, ETriggerEvent::Started, this, &APanLingPlayerController::FkeyPressed);
		}
		if (InventorAction)
		{
			EnhancedInputComponent->BindAction(InventorAction, ETriggerEvent::Started, this, &APanLingPlayerController::Inventory);
		}
	}
}

void APanLingPlayerController::Move(const FInputActionValue& Value)
{
	if (!PanLingCharacter) return;
	if (PanLingCharacter->GetActionState() != EActionState::EAS_Unoccupied) return;
	FVector2D MoveVector = Value.Get<FVector2D>();

	const FRotator Rotation = PanLingCharacter->GetControlRotation();
	const FRotator YawRotation(0, Rotation.Yaw, 0);

	const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	PanLingCharacter->AddMovementInput(ForwardDirection, MoveVector.Y);
	PanLingCharacter->AddMovementInput(RightDirection, MoveVector.X);
}

void APanLingPlayerController::Look(const FInputActionValue& Value)
{
	if (!PanLingCharacter) return;
	if (PanLingCharacter->GetLockTarget()) return;
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	PanLingCharacter->AddControllerYawInput(LookAxisVector.X);
	PanLingCharacter->AddControllerPitchInput(LookAxisVector.Y);
}

void APanLingPlayerController::Jump()
{
	if (PanLingCharacter)
	{
		PanLingCharacter->Jump();
	}
}

void APanLingPlayerController::StopJumping()
{
	if (PanLingCharacter)
	{
		PanLingCharacter->StopJumping();
	}
}

void APanLingPlayerController::EKeyPressed()
{
	if (PanLingCharacter)
	{
		PanLingCharacter->EKeyPressed();
	}
}

void APanLingPlayerController::Attack()
{
	if (PanLingCharacter)
	{
		PanLingCharacter->Attack();
	}
}

void APanLingPlayerController::Dodge()
{
	if (PanLingCharacter)
	{
		PanLingCharacter->Dodge();
	}
}

void APanLingPlayerController::Lock()
{
	if (PanLingCharacter)
	{
		PanLingCharacter->Lock();
	}
}

void APanLingPlayerController::FkeyPressed()
{
	if (PanLingCharacter)
	{
		PanLingCharacter->FKeyPressed();
	}
}

void APanLingPlayerController::Inventory()
{
	APanLingHUD* PanLingHUD = Cast<APanLingHUD>(this->GetHUD());
	if (PanLingHUD)
	{
		UInventoryWidget* InventoryWidget = PanLingHUD->GetPanLingInventory();
		if (InventoryWidget && InventoryWidget->Visibility == ESlateVisibility::Hidden)
		{
			InventoryWidget->SetVisibility(ESlateVisibility::Visible);
			bShowMouseCursor = true;

			FInputModeGameAndUI InputMode;
			InputMode.SetWidgetToFocus(InventoryWidget->TakeWidget());
			InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			SetInputMode(InputMode);
		}
		else if (InventoryWidget && InventoryWidget->Visibility == ESlateVisibility::Visible)
		{
			InventoryWidget->SetVisibility(ESlateVisibility::Hidden);
			InventoryWidget->CloseContextMenu();
			bShowMouseCursor = false;

			FInputModeGameOnly InputMode;
			SetInputMode(InputMode);
		}
	}
}
