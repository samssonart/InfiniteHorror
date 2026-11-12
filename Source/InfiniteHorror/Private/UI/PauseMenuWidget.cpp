// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.


#include "UI/PauseMenuWidget.h"
#include "UI/ConfirmationDialogWidget.h"
#include "UI/MenuButton.h"
#include "InfiniteHorror/GameManager.h"
#include "CommonInputModeTypes.h"
#include "Input/UIActionBindingHandle.h"
#include "InfiniteHorrorLog.h"

UPauseMenuWidget::UPauseMenuWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, FrontEndMap(FSoftObjectPath(TEXT("/Game/Levels/L_FrontEnd.L_FrontEnd")))
{
	// The back action (if configured in CommonUI settings) behaves like Resume.
	bIsBackHandler = true;

	AddDefaultEntry(NSLOCTEXT("PauseMenu", "Resume", "RESUME"), GET_FUNCTION_NAME_CHECKED(UPauseMenuWidget, ResumeGame));
	AddDefaultEntry(NSLOCTEXT("PauseMenu", "Settings", "SETTINGS"), GET_FUNCTION_NAME_CHECKED(UPauseMenuWidget, OpenSettings));
	AddDefaultEntry(NSLOCTEXT("PauseMenu", "QuitToMainMenu", "MAIN MENU"), GET_FUNCTION_NAME_CHECKED(UPauseMenuWidget, QuitToMainMenu));
}

TOptional<FUIInputConfig> UPauseMenuWidget::GetDesiredInputConfig() const
{
	return FUIInputConfig(ECommonInputMode::All, EMouseCaptureMode::NoCapture);
}

void UPauseMenuWidget::ResumeGame()
{
	DeactivateWidget();
}

void UPauseMenuWidget::OpenSettings_Implementation()
{
	PushScreen(SettingsScreenClass);
}

void UPauseMenuWidget::QuitToMainMenu()
{
	if (bQuitRequested)
	{
		return;
	}

	UConfirmationDialogWidget* Dialog = Cast<UConfirmationDialogWidget>(PushModal(QuitConfirmationClass));
	if (!Dialog)
	{
		return;
	}

	Dialog->Setup(
		NSLOCTEXT("PauseMenu", "QuitConfirmMessage", "You will lose all progress for this run. Are you sure you want to quit?"),
		NSLOCTEXT("PauseMenu", "QuitConfirm", "CONFIRM"),
		NSLOCTEXT("PauseMenu", "QuitCancel", "KEEP GOING"),
		FOnConfirmationResult::CreateUObject(this, &UPauseMenuWidget::HandleQuitConfirmation));
}

void UPauseMenuWidget::HandleQuitConfirmation(bool bConfirmed)
{
	if (!bConfirmed)
	{
		// Back on the button that opened the dialog rather than the top of the menu. Also kept as the
		// desired focus target in case CommonUI refocuses the menu after the dialog's layer goes away.
		UMenuButton* QuitButton = FindEntryButton(GET_FUNCTION_NAME_CHECKED(UPauseMenuWidget, QuitToMainMenu));
		FocusOverride = QuitButton;
		if (QuitButton)
		{
			QuitButton->SetFocus();
		}
		return;
	}

	UGameManager* GameManager = GetGameInstance<UGameManager>();
	if (!GameManager)
	{
		UE_LOG(LogInfiniteHorror, Error, TEXT("%s: The game instance is not a UGameManager; cannot return to the main menu."), *GetName());
		return;
	}

	if (GameManager->OpenMapWithLoadingScreen(FrontEndMap))
	{
		// The world is torn down by the travel; just stop further clicks until then.
		bQuitRequested = true;
		SetIsEnabled(false);
	}
}

void UPauseMenuWidget::NativeOnDeactivated()
{
	// The stack may pool and reuse this instance, so a reopened pause menu starts on its first button.
	FocusOverride.Reset();
	Super::NativeOnDeactivated();
}

UWidget* UPauseMenuWidget::NativeGetDesiredFocusTarget() const
{
	if (UWidget* Override = FocusOverride.Get())
	{
		return Override;
	}
	return Super::NativeGetDesiredFocusTarget();
}
