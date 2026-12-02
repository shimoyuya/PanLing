// Fill out your copyright notice in the Description page of Project Settings.


#include "Game/PanLingPlayerController.h"
#include "Blueprint/UserWidget.h"
#include "Characters/PanLingCharacter.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "HUD/PanLingHUD.h"
#include "HUD/InventoryWidget.h"
#include "HUD/StartMenuWidget.h"
#include "HUD/PauseMenuWidget.h"
#include "Components/InventoryComponent.h"
#include "GameFramework/PlayerInput.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Subsystems/PLGYGameFlowSubsystem.h"
#include "Subsystems/PLGYQuestSubsystem.h"
#include "TimerManager.h"

void APanLingPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// 从死亡界面重开关卡时，GameViewportClient 会跨关卡重载保留上一局的输入模式：
	// FInputModeUIOnly 设置过 GameViewportClient.SetIgnoreInput(true)，新控制器必须显式恢复，
	// 否则角色无法接受任何输入。
	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;
	SetIgnoreMoveInput(false);
	SetIgnoreLookInput(false);

	PanLingCharacter = Cast<APanLingCharacter>(GetPawn());
	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	check(Subsystem);
	if (PanLingContext)
	{
		Subsystem->AddMappingContext(PanLingContext, 0);
	}

	// 下一帧再按流程显示开始菜单：确保 HUD 已创建好菜单控件，且输入模式已重置
	GetWorldTimerManager().SetTimerForNextTick(
		FTimerDelegate::CreateUObject(this, &APanLingPlayerController::TryShowStartMenuAtLevelStart));
}

void APanLingPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	// BeginPlay 时可能还未 Possess（例如重开关卡），这里保证拿到当前角色
	PanLingCharacter = Cast<APanLingCharacter>(InPawn);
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

		if (PauseAction)
		{
			EnhancedInputComponent->BindAction(PauseAction, ETriggerEvent::Started, this, &APanLingPlayerController::TogglePauseMenu);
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
	// 死亡后不允许再打开任何界面
	if (bDeathRestartPending || (PanLingCharacter && PanLingCharacter->IsDead()))
	{
		return;
	}

	// 菜单打开时不允许再打开背包
	if (bStartMenuActive || bPauseMenuActive)
	{
		return;
	}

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

void APanLingPlayerController::HandlePlayerDeath()
{
	if (bDeathRestartPending)
	{
		return;
	}
	bDeathRestartPending = true;

	// 死亡时若背包仍开着（正常流程不会，因为暂停时不会受伤），先关闭并解除暂停
	if (bInventoryOpen)
	{
		CloseInventory();
	}

	// 锁定移动/视角输入，避免死亡后还能转镜头
	SetIgnoreMoveInput(true);
	SetIgnoreLookInput(true);

	if (DeathScreenClass)
	{
		DeathScreen = CreateWidget<UUserWidget>(this, DeathScreenClass);
		if (DeathScreen)
		{
			DeathScreen->AddToViewport(100);

			bShowMouseCursor = true;
			FInputModeUIOnly InputMode;
			InputMode.SetWidgetToFocus(DeathScreen->TakeWidget());
			InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			SetInputMode(InputMode);
		}
	}

	UE_LOG(LogTemp, Log, TEXT("APanLingPlayerController: 玩家死亡，死亡界面=%s"),
		DeathScreen ? TEXT("已显示") : TEXT("未配置"));

	// 配了死亡界面就等按钮触发重生；没配界面则 3 秒后自动重开关卡兜底
	float RestartDelay = DeathRestartDelay;
	if (!DeathScreen && RestartDelay <= 0.f)
	{
		RestartDelay = 3.f;
		UE_LOG(LogTemp, Warning, TEXT("APanLingPlayerController: 未配置 DeathScreenClass，3 秒后自动重开关卡。"));
	}

	if (RestartDelay > 0.f)
	{
		GetWorldTimerManager().SetTimer(
			DeathRestartTimer,
			this,
			&APanLingPlayerController::RestartLevelAfterDeath,
			RestartDelay,
			false);
	}
}

void APanLingPlayerController::RespawnPlayer()
{
	if (!bDeathRestartPending)
	{
		return;
	}

	// 取消可能存在的自动重开计时
	GetWorldTimerManager().ClearTimer(DeathRestartTimer);

	if (DeathScreen)
	{
		DeathScreen->RemoveFromParent();
		DeathScreen = nullptr;
	}

	bDeathRestartPending = false;

	// 恢复输入与鼠标/输入模式
	SetIgnoreMoveInput(false);
	SetIgnoreLookInput(false);
	bShowMouseCursor = false;
	SetInputMode(FInputModeGameOnly());

	APanLingCharacter* PlayerCharacter = IsValid(PanLingCharacter) ? PanLingCharacter : Cast<APanLingCharacter>(GetPawn());
	if (PlayerCharacter)
	{
		PlayerCharacter->Respawn();
	}
}

void APanLingPlayerController::RestartLevelAfterDeath()
{
	GetWorldTimerManager().ClearTimer(DeathRestartTimer);

	// 重开前清理死亡界面与输入模式：GameViewportClient 跨关卡常驻，
	// 不恢复 GameOnly 会让新关卡的玩家完全无法操作。
	if (DeathScreen)
	{
		DeathScreen->RemoveFromParent();
		DeathScreen = nullptr;
	}

	bDeathRestartPending = false;
	SetIgnoreMoveInput(false);
	SetIgnoreLookInput(false);
	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;

	const FString LevelName = UGameplayStatics::GetCurrentLevelName(this, true);
	if (LevelName.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("APanLingPlayerController: 取不到当前关卡名，取消重开。"));
		return;
	}

	UGameplayStatics::OpenLevel(this, FName(*LevelName));
}

void APanLingPlayerController::TogglePauseMenu()
{
	// 开始菜单已经暂停，不再叠加暂停菜单
	if (bStartMenuActive)
	{
		return;
	}

	if (bPauseMenuActive)
	{
		ClosePauseMenu();
		return;
	}

	// 暂停中（背包等）不打开暂停菜单
	if (IsPaused())
	{
		return;
	}

	// 对话中不打开暂停菜单
	if (PanLingCharacter && PanLingCharacter->IsDialogueActive())
	{
		return;
	}

	OpenPauseMenu();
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

	// ESC 关闭暂停菜单的兜底：
	// IA_Pause 没有勾选 “Trigger When Paused” 时，暂停中 Enhanced Input 不会派发动作，
	// 这里直接处理关闭；勾选后由增强输入统一处理，避免两条路径重复开/关。
	const bool bPauseActionHandlesPaused = PauseAction && PauseAction->bTriggerWhenPaused;
	if (Params.Event == IE_Pressed && Params.Key == EKeys::Escape && !bPauseActionHandlesPaused)
	{
		if (bPauseMenuActive)
		{
			ClosePauseMenu();
			return true;
		}

		if (bInventoryOpen)
		{
			CloseInventory();
			return true;
		}
	}

	return Super::InputKey(Params);
}

void APanLingPlayerController::TryShowStartMenuAtLevelStart()
{
	if (bStartMenuActive)
	{
		return;
	}

	// 只有请求了开始菜单才显示（死亡重开关卡不会弹开始菜单）
	if (UPLGYGameFlowSubsystem* GameFlow = UPLGYGameFlowSubsystem::Get(this))
	{
		if (!GameFlow->ConsumeStartMenuRequest())
		{
			return;
		}
	}

	ShowStartMenu();
}

void APanLingPlayerController::ShowStartMenu()
{
	UStartMenuWidget* Menu = GetStartMenuWidget();
	if (!Menu)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("APanLingPlayerController: 未配置开始菜单（BP_PanLingHUD 的 StartMenuWidgetClass）。"));
		return;
	}

	Menu->SetVisibility(ESlateVisibility::Visible);

	bStartMenuActive = true;
	bPauseMenuActive = false;

	UGameplayStatics::SetGamePaused(this, true);
	bShowMouseCursor = true;

	FInputModeGameAndUI InputMode;
	InputMode.SetWidgetToFocus(Menu->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
}

void APanLingPlayerController::StartGameFromStartMenu()
{
	if (!bStartMenuActive)
	{
		return;
	}

	// 新游戏：清空任务进度
	if (UPLGYQuestSubsystem* QuestSubsystem = UPLGYQuestSubsystem::Get(this))
	{
		QuestSubsystem->ResetAllQuests();
	}

	if (UStartMenuWidget* Menu = GetStartMenuWidget())
	{
		Menu->SetVisibility(ESlateVisibility::Hidden);
	}

	ResumeGameplay();

	UE_LOG(LogTemp, Log, TEXT("APanLingPlayerController: 开始游戏。"));
}

void APanLingPlayerController::ContinueGameFromStartMenu()
{
	if (!bStartMenuActive)
	{
		return;
	}

	if (UStartMenuWidget* Menu = GetStartMenuWidget())
	{
		Menu->SetVisibility(ESlateVisibility::Hidden);
	}

	ResumeGameplay();

	// 暂无存档系统：继续游戏 = 恢复当前关卡进度
	UE_LOG(LogTemp, Log, TEXT("APanLingPlayerController: 继续游戏（暂无存档系统，直接恢复当前关卡）。"));
}

void APanLingPlayerController::OpenPauseMenu()
{
	if (bStartMenuActive || bPauseMenuActive)
	{
		return;
	}

	UPauseMenuWidget* Menu = GetPauseMenuWidget();
	if (!Menu)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("APanLingPlayerController: 未配置暂停菜单（BP_PanLingHUD 的 PauseMenuWidgetClass）。"));
		return;
	}

	Menu->SetVisibility(ESlateVisibility::Visible);

	bPauseMenuActive = true;

	UGameplayStatics::SetGamePaused(this, true);
	bShowMouseCursor = true;

	FInputModeGameAndUI InputMode;
	InputMode.SetWidgetToFocus(Menu->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
}

void APanLingPlayerController::ClosePauseMenu()
{
	if (!bPauseMenuActive)
	{
		return;
	}

	if (UPauseMenuWidget* Menu = GetPauseMenuWidget())
	{
		Menu->SetVisibility(ESlateVisibility::Hidden);
	}

	ResumeGameplay();
}

void APanLingPlayerController::ResumeGameFromPauseMenu()
{
	ClosePauseMenu();
}

void APanLingPlayerController::ResumeGameplay()
{
	bStartMenuActive = false;
	bPauseMenuActive = false;

	UGameplayStatics::SetGamePaused(this, false);
	bShowMouseCursor = false;
	SetInputMode(FInputModeGameOnly());
	SetIgnoreMoveInput(false);
	SetIgnoreLookInput(false);
}

void APanLingPlayerController::ReturnToStartMenu()
{
	// 下一次关卡开始时显示开始菜单
	if (UPLGYGameFlowSubsystem* GameFlow = UPLGYGameFlowSubsystem::Get(this))
	{
		GameFlow->RequestStartMenu();
	}

	if (UPauseMenuWidget* Menu = GetPauseMenuWidget())
	{
		Menu->SetVisibility(ESlateVisibility::Hidden);
	}

	bPauseMenuActive = false;
	UGameplayStatics::SetGamePaused(this, false);

	const FString LevelName = UGameplayStatics::GetCurrentLevelName(this, true);
	if (LevelName.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("APanLingPlayerController: 取不到当前关卡名，无法返回开始界面。"));
		return;
	}

	UGameplayStatics::OpenLevel(this, FName(*LevelName));
}

void APanLingPlayerController::QuitGameFromMenu()
{
	UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}

UStartMenuWidget* APanLingPlayerController::GetStartMenuWidget()
{
	if (APanLingHUD* HUD = Cast<APanLingHUD>(GetHUD()))
	{
		return HUD->GetStartMenuWidget();
	}

	return nullptr;
}

UPauseMenuWidget* APanLingPlayerController::GetPauseMenuWidget()
{
	if (APanLingHUD* HUD = Cast<APanLingHUD>(GetHUD()))
	{
		return HUD->GetPauseMenuWidget();
	}

	return nullptr;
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
