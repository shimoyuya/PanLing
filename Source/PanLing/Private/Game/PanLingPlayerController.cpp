// Fill out your copyright notice in the Description page of Project Settings.


#include "Game/PanLingPlayerController.h"
#include "Characters/PanLingCharacter.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "HUD/PanLingHUD.h"
#include "HUD/InventoryWidget.h"
#include "Components/InventoryComponent.h"
#include "GameFramework/PlayerInput.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"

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
	// 暂停期间 Enhanced Input 默认不派发动作（UInputAction::bTriggerWhenPaused 为 false），
	// 关闭背包由 InputKey 处理，这里只负责打开，避免两条路径重复切换。
	if (IsPaused())
	{
		return;
	}

	// 对话是互斥界面，避免两个界面同时抢占输入模式与暂停状态
	if (PanLingCharacter && PanLingCharacter->IsDialogueActive())
	{
		return;
	}

	OpenInventory();
}

bool APanLingPlayerController::InputKey(const FInputKeyParams& Params)
{
	if (bInventoryOpen && Params.Event == IE_Pressed && Params.Key == EKeys::B)
	{
		CloseInventory();
		// 吞掉这次按键：不交给 Super 记录按键状态，否则解除暂停后 Enhanced Input
		// 读到 B 仍处于按下状态，会在下一帧立刻把背包重新打开。
		return true;
	}

	return Super::InputKey(Params);
}

void APanLingPlayerController::OpenInventory()
{
	UInventoryWidget* Widget = GetInventoryWidget();
	if (!Widget)
	{
		return;
	}

	// 先暂停再打开界面：暂停失败就不打开，避免出现“背包开着但角色仍可操作”的状态
	if (!UGameplayStatics::SetGamePaused(this, true) || !IsPaused())
	{
		UE_LOG(LogTemp, Warning, TEXT("APanLingPlayerController: 游戏暂停失败，已取消打开背包。"));
		UGameplayStatics::SetGamePaused(this, false);
		return;
	}

	bInventoryOpen = true;

	Widget->SetVisibility(ESlateVisibility::Visible);
	bShowMouseCursor = true;

	FInputModeGameAndUI InputMode;
	InputMode.SetWidgetToFocus(Widget->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
}

void APanLingPlayerController::CloseInventory()
{
	// 即使取不到控件也要恢复暂停状态，避免永远卡在暂停里
	if (UInventoryWidget* Widget = GetInventoryWidget())
	{
		Widget->SetVisibility(ESlateVisibility::Hidden);
		Widget->CloseContextMenu();
	}

	bInventoryOpen = false;

	bShowMouseCursor = false;
	SetInputMode(FInputModeGameOnly());

	UGameplayStatics::SetGamePaused(this, false);
}

UInventoryWidget* APanLingPlayerController::GetInventoryWidget()
{
	if (!InventoryWidget)
	{
		if (APanLingHUD* PanLingHUD = Cast<APanLingHUD>(GetHUD()))
		{
			InventoryWidget = PanLingHUD->GetPanLingInventory();
		}
	}
	return InventoryWidget;
}
