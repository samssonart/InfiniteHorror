// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.


#include "Player/MainCharacterController.h"
#include "UI/PauseMenuWidget.h"
#include "UI/MenuStackHostWidget.h"
#include "Widgets/CommonActivatableWidgetContainer.h"
#include "InfiniteHorrorLog.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "EnhancedInputSubsystems.h"
#include "Player/InputRebinding.h"
#include "CommonInputModeTypes.h"
#include "Input/CommonUIActionRouterBase.h"
#include "Input/UIActionBindingHandle.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/LocalPlayer.h"

AMainCharacterController::AMainCharacterController()
{
	// Find the Input Action asset as a default; can be overridden per Blueprint.
	static ConstructorHelpers::FObjectFinder<UInputAction> PauseMenuActionFinder(TEXT("/Game/Input/IA_PauseMenu"));
	if (PauseMenuActionFinder.Succeeded())
	{
		PauseMenuAction = PauseMenuActionFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputMappingContext> MappingContextFinder(TEXT("/Game/Input/IMC_MainCharacter"));
	if (MappingContextFinder.Succeeded())
	{
		RebindableMappingContext = MappingContextFinder.Object;
	}
}

void AMainCharacterController::BeginPlay()
{
	Super::BeginPlay();
	ApplyGameInputConfig();

	if (IsLocalController())
	{
		InputRebinding::RegisterMappingContext(GetLocalPlayer(), RebindableMappingContext);
	}
}

void AMainCharacterController::ApplyGameInputConfig()
{
	if (UCommonUIActionRouterBase* ActionRouter = ULocalPlayer::GetSubsystem<UCommonUIActionRouterBase>(GetLocalPlayer()))
	{
		ActionRouter->SetActiveUIInputConfig(FUIInputConfig(ECommonInputMode::Game, EMouseCaptureMode::CapturePermanently_IncludingInitialMouseDown));
	}
}

void AMainCharacterController::SetupInputComponent()
{
	Super::SetupInputComponent();
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent))
	{
		if (PauseMenuAction)
		{
			EnhancedInputComponent->BindAction(PauseMenuAction, ETriggerEvent::Started, this, &AMainCharacterController::TogglePauseMenu);
		}
		else
		{
			UE_LOG(LogInfiniteHorror, Warning, TEXT("%s: PauseMenuAction is not set; pause menu input will not be bound."), *GetName());
		}
	}

	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AMainCharacterController::HandleEscapeKey).bExecuteWhenPaused = true;
	InputComponent->BindKey(EKeys::Gamepad_Special_Right, IE_Pressed, this, &AMainCharacterController::HandleGamepadStartKey).bExecuteWhenPaused = true;
}

void AMainCharacterController::HandleReservedPauseKey(FKey Key)
{
	// While the Menu action still uses this key it already toggled the menu; don't toggle it back.
	if (PauseMenuAction)
	{
		if (const UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			if (Subsystem->QueryKeysMappedToAction(PauseMenuAction).Contains(Key))
			{
				return;
			}
		}
	}
	TogglePauseMenu();
}

void AMainCharacterController::TogglePauseMenu()
{
	if (IsPauseMenuOpen())
	{
		// A dialog over the menu is dismissed first, the same as cancelling it.
		if (UCommonActivatableWidget* Dialog = PauseMenuHost->GetModalStack()->GetActiveWidget())
		{
			Dialog->DeactivateWidget();
			return;
		}

		// With a screen such as Settings open on top of the pause menu, the pause key steps back
		// to the pause menu instead of resuming straight away.
		UCommonActivatableWidget* TopScreen = PauseMenuHost->GetStack()->GetActiveWidget();
		if (TopScreen && TopScreen != PauseMenuWidget)
		{
			TopScreen->DeactivateWidget();
		}
		else
		{
			ClosePauseMenu();
		}
	}
	else if (GetPawn())
	{
		// No pawn means the terrain is still loading. The menu would be hidden behind the loading
		// overlay, and pausing would stop the timers that end the load.
		OpenPauseMenu();
	}
}

bool AMainCharacterController::IsPauseMenuOpen() const
{
	return bPauseMenuOpen;
}

void AMainCharacterController::OpenPauseMenu()
{
	if (IsPauseMenuOpen())
	{
		return;
	}

	if (!PauseMenuClass)
	{
		UE_LOG(LogInfiniteHorror, Warning, TEXT("%s: PauseMenuClass is not set; cannot open the pause menu."), *GetName());
		return;
	}

	if (!PauseMenuHost)
	{
		PauseMenuHost = CreateWidget<UMenuStackHostWidget>(this, UMenuStackHostWidget::StaticClass());
		if (!PauseMenuHost || !PauseMenuHost->GetStack())
		{
			return;
		}
		PauseMenuHost->GetStack()->OnDisplayedWidgetChanged().AddUObject(this, &AMainCharacterController::HandlePauseStackChanged);
	}

	// In the viewport first, so the stack has built its switcher when the menu is pushed.
	if (!PauseMenuHost->IsInViewport())
	{
		PauseMenuHost->AddToViewport(PauseMenuZOrder);
	}

	SetPause(true);
	bPauseMenuOpen = true;

	// Pushing activates the menu, which hands focus and its input config to CommonUI.
	PauseMenuWidget = PauseMenuHost->GetStack()->AddWidget<UPauseMenuWidget>(PauseMenuClass);
	if (!PauseMenuWidget)
	{
		HandlePauseStackChanged(nullptr);
		return;
	}
	PauseMenuWidget->SetOwningStack(PauseMenuHost->GetStack(), PauseMenuHost->GetModalStack());
	OnPauseMenuStateChanged.Broadcast(true);
}

void AMainCharacterController::ClosePauseMenu()
{
	if (IsPauseMenuOpen())
	{
		// Dialogs first, so a cancelled dialog's focus handling runs while its menu is still active.
		PauseMenuHost->GetModalStack()->ClearWidgets();
		// Closes the pause menu and any screen opened on top of it; the stack then reports that it is empty.
		PauseMenuHost->GetStack()->ClearWidgets();
	}
}

void AMainCharacterController::HandlePauseStackChanged(UCommonActivatableWidget* DisplayedWidget)
{
	// Moving between the pause menu and screens opened from it keeps the game paused. Only an
	// empty stack (Resume, the pause key, or ClosePauseMenu) ends the pause.
	if (DisplayedWidget || !bPauseMenuOpen)
	{
		return;
	}

	bPauseMenuOpen = false;
	PauseMenuWidget = nullptr;
	PauseMenuHost->RemoveFromParent();
	SetPause(false);
	ApplyGameInputConfig();

	OnPauseMenuStateChanged.Broadcast(false);
}
