// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.


#include "UI/GraphicsSettingsWidget.h"
#include "UI/GraphicsSettingRowWidget.h"
#include "UI/ConfirmationDialogWidget.h"
#include "UI/MenuButton.h"
#include "UI/SettingsScreenWidget.h"
#include "GameLogic/GameSettings.h"
#include "GameLogic/GraphicsSettingOptions.h"
#include "InfiniteHorrorLog.h"
#include "CommonRotator.h"
#include "Components/PanelWidget.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/VerticalBoxSlot.h"

#define LOCTEXT_NAMESPACE "Settings"

UGraphicsSettingsWidget::UGraphicsSettingsWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SectionTitle = LOCTEXT("GraphicsSection", "GRAPHICS");
}

void UGraphicsSettingsWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (ApplyButton)
	{
		ApplyButton->OnClicked().AddUObject(this, &UGraphicsSettingsWidget::ApplyPendingChanges);
	}
	if (RevertButton)
	{
		RevertButton->OnClicked().AddUObject(this, &UGraphicsSettingsWidget::RevertPendingChanges);
	}
}

void UGraphicsSettingsWidget::RefreshFromSettings()
{
	// While "Keep these settings?" is up, the applied and previous states are already in flight.
	if (!bAwaitingConfirmation)
	{
		if (const UGameSettings* Settings = GetGameSettings())
		{
			AppliedState = FGraphicsSettingsState::Capture(*Settings);
			PendingState = AppliedState;
		}
	}

	if (Rows.Num() == 0)
	{
		BuildRows();
	}
	RefreshRows();

	Super::RefreshFromSettings();
}

void UGraphicsSettingsWidget::BuildRows()
{
	RowContainer->ClearChildren();
	Rows.Reset();
	ActiveOptions.Reset();

	if (!RowClass)
	{
		UE_LOG(LogInfiniteHorror, Warning, TEXT("%s: RowClass is not set; the graphics page will be empty."), *GetName());
		return;
	}

	if (Options.Num() > 0)
	{
		for (UGraphicsSettingOption* Option : Options)
		{
			if (Option && Option->IsSupported())
			{
				ActiveOptions.Add(Option);
			}
		}
	}
	else
	{
		UGraphicsSettingOption::CreateDefaultOptions(this, ActiveOptions);
	}

	for (UGraphicsSettingOption* Option : ActiveOptions)
	{
		UGraphicsSettingRowWidget* Row = CreateWidget<UGraphicsSettingRowWidget>(this, RowClass);
		if (!Row)
		{
			continue;
		}
		Row->SetOption(Option);
		Row->OnChoiceSelected().AddUObject(this, &UGraphicsSettingsWidget::HandleChoiceSelected);

		UPanelSlot* RowSlot = RowContainer->AddChild(Row);
		if (UVerticalBoxSlot* BoxSlot = Cast<UVerticalBoxSlot>(RowSlot))
		{
			BoxSlot->SetPadding(RowPadding);
			BoxSlot->SetHorizontalAlignment(HAlign_Fill);
		}
		else if (UScrollBoxSlot* ScrollSlot = Cast<UScrollBoxSlot>(RowSlot))
		{
			ScrollSlot->SetPadding(RowPadding);
			ScrollSlot->SetHorizontalAlignment(HAlign_Fill);
		}
		Rows.Add(Row);
	}
}

void UGraphicsSettingsWidget::RefreshRows()
{
	// Every row, since options depend on each other (overall quality sets the groups, the window mode
	// decides the resolutions, the lighting methods decide whether hardware ray tracing shows).
	for (UGraphicsSettingRowWidget* Row : Rows)
	{
		Row->Refresh(PendingState);
	}

	const bool bCanEdit = HasPendingChanges() && !bAwaitingConfirmation;
	if (ApplyButton)
	{
		ApplyButton->SetIsEnabled(bCanEdit);
	}
	if (RevertButton)
	{
		RevertButton->SetIsEnabled(bCanEdit);
	}
}

void UGraphicsSettingsWidget::HandleChoiceSelected(UGraphicsSettingRowWidget* Row, int32 Index)
{
	LastEditedRow = Row;
	if (UGraphicsSettingOption* Option = Row->GetOption())
	{
		Option->SelectIndex(PendingState, Index);
	}
	RefreshRows();
}

bool UGraphicsSettingsWidget::HasPendingChanges() const
{
	return PendingState != AppliedState;
}

void UGraphicsSettingsWidget::RevertPendingChanges()
{
	PendingState = AppliedState;
	RefreshRows();
}

void UGraphicsSettingsWidget::DiscardPendingChanges()
{
	RevertPendingChanges();
}

void UGraphicsSettingsWidget::ApplyToGame(UGameSettings& Settings, const FGraphicsSettingsState& State)
{
	State.ApplyTo(Settings);
	Settings.ApplySettingsWithoutSaving();
}

void UGraphicsSettingsWidget::ApplyPendingChanges()
{
	UGameSettings* Settings = GetGameSettings();
	if (!Settings || bAwaitingConfirmation || !HasPendingChanges())
	{
		return;
	}

	// Restoring the previous state must also put back console variables only the new state sets.
	FGraphicsSettingsState PreviousState = AppliedState;
	PreviousState.RecordLiveConsoleVariables(PendingState);
	const bool bNeedsConfirmation = PendingState.NeedsDisplayConfirmation(PreviousState);

	// Get the "Keep these settings?" dialog before changing anything. A display mode the player can't
	// confirm (or read) must never be kept without the timed revert, so without the dialog nothing applies.
	UConfirmationDialogWidget* Dialog = nullptr;
	if (bNeedsConfirmation)
	{
		USettingsScreenWidget* Screen = GetOwningScreen();
		Dialog = Screen ? Cast<UConfirmationDialogWidget>(Screen->PushModal(ConfirmationDialogClass)) : nullptr;
		if (!ensureMsgf(Dialog, TEXT("%s: Cannot ask to keep the display settings (ConfirmationDialogClass unset, or the settings screen has no modal stack). Resolution and window mode changes are not applied."), *GetName()))
		{
			UE_LOG(LogInfiniteHorror, Error, TEXT("%s: Display settings not applied: no confirmation dialog."), *GetName());
			return;
		}
	}

	ApplyToGame(*Settings, PendingState);
	AppliedState = PendingState;

	if (Dialog)
	{
		bAwaitingConfirmation = true;
		Dialog->Setup(LOCTEXT("KeepSettings", "Keep these display settings?"),
			LOCTEXT("KeepConfirm", "KEEP"), LOCTEXT("KeepRevert", "REVERT"),
			FOnConfirmationResult::CreateUObject(this, &UGraphicsSettingsWidget::HandleKeepSettingsResult, PreviousState));
		Dialog->StartCountdown(KeepSettingsSeconds, LOCTEXT("KeepSettingsCountdown", "Keep these display settings?\nReverting in {Seconds} seconds."));
	}
	else
	{
		HandleKeepSettingsResult(true, PreviousState);
	}

	RefreshRows();
}

void UGraphicsSettingsWidget::HandleKeepSettingsResult(bool bKeep, FGraphicsSettingsState PreviousState)
{
	bAwaitingConfirmation = false;

	UGameSettings* Settings = GetGameSettings();
	if (!Settings)
	{
		return;
	}

	if (!bKeep)
	{
		ApplyToGame(*Settings, PreviousState);
		// The snapshot's live console variable values become explicit; capture what is stored now.
		AppliedState = FGraphicsSettingsState::Capture(*Settings);
		PendingState = AppliedState;
	}

	// Either way the current mode is now the confirmed one, and only now is it written to disk.
	Settings->ConfirmVideoMode();
	Settings->SaveSettings();

	RefreshRows();
	if (UWidget* FocusTarget = GetDesiredFocusTarget())
	{
		FocusTarget->SetFocus();
	}
}

UWidget* UGraphicsSettingsWidget::GetDesiredFocusTarget() const
{
	if (const UGraphicsSettingRowWidget* Row = LastEditedRow.Get(); Row && Row->IsVisible())
	{
		return Row->GetRotator();
	}
	for (const UGraphicsSettingRowWidget* Row : Rows)
	{
		if (Row->IsVisible())
		{
			return Row->GetRotator();
		}
	}
	return nullptr;
}

#undef LOCTEXT_NAMESPACE
