// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.


#include "UI/InputSettingsWidget.h"
#include "UI/InputBindingRowWidget.h"
#include "UI/KeyBindingButton.h"
#include "UI/ConfirmationDialogWidget.h"
#include "UI/MenuButton.h"
#include "UI/SettingsScreenWidget.h"
#include "InfiniteHorrorLog.h"
#include "CommonInputSubsystem.h"
#include "Components/PanelWidget.h"
#include "Components/VerticalBoxSlot.h"
#include "InputMappingContext.h"
#include "UserSettings/EnhancedInputUserSettings.h"
#include "UObject/ConstructorHelpers.h"
#include "GameplayTagContainer.h"

#define LOCTEXT_NAMESPACE "Settings"

UInputSettingsWidget::UInputSettingsWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SectionTitle = LOCTEXT("InputSection", "INPUT");

	// Default context; can be overridden per Blueprint.
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> MappingContextFinder(TEXT("/Game/Input/IMC_MainCharacter"));
	if (MappingContextFinder.Succeeded())
	{
		MappingContext = MappingContextFinder.Object;
	}
}

void UInputSettingsWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (ResetAllButton)
	{
		ResetAllButton->OnClicked().AddUObject(this, &UInputSettingsWidget::HandleResetAllClicked);
	}
}

void UInputSettingsWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// Follow the device in use, so the rows show (and rebind) the gamepad keys once a pad is touched.
	if (UCommonInputSubsystem* InputSubsystem = UCommonInputSubsystem::Get(GetOwningLocalPlayer()))
	{
		InputMethodChangedHandle = InputSubsystem->OnInputMethodChangedNative.AddUObject(this, &UInputSettingsWidget::HandleInputMethodChanged);
	}
}

void UInputSettingsWidget::NativeDestruct()
{
	if (UCommonInputSubsystem* InputSubsystem = UCommonInputSubsystem::Get(GetOwningLocalPlayer()))
	{
		InputSubsystem->OnInputMethodChangedNative.Remove(InputMethodChangedHandle);
	}
	InputMethodChangedHandle.Reset();

	Super::NativeDestruct();
}

UEnhancedInputUserSettings* UInputSettingsWidget::GetUserSettings() const
{
	// Registering here covers the front end, where no player character has added the context yet.
	return InputRebinding::RegisterMappingContext(GetOwningLocalPlayer(), MappingContext);
}

void UInputSettingsWidget::RefreshFromSettings()
{
	if (const UEnhancedInputUserSettings* Settings = GetUserSettings())
	{
		if (Rows.Num() == 0)
		{
			BuildRows(*Settings);
		}
		RefreshRows();
	}

	Super::RefreshFromSettings();
}

void UInputSettingsWidget::BuildRows(const UEnhancedInputUserSettings& Settings)
{
	RowContainer->ClearChildren();
	Rows.Reset();

	if (!MappingContext)
	{
		UE_LOG(LogInfiniteHorror, Warning, TEXT("%s: MappingContext is not set; the input page will be empty."), *GetName());
		return;
	}
	if (!RowClass)
	{
		UE_LOG(LogInfiniteHorror, Warning, TEXT("%s: RowClass is not set; the input page will be empty."), *GetName());
		return;
	}

	// One row per mapping name, in the order the context lists them. Keyboard and gamepad mappings of
	// an action share a name, and so a row.
	TArray<FName> MappingNames;
	for (const FEnhancedActionKeyMapping& Mapping : MappingContext->GetMappings())
	{
		if (Mapping.IsPlayerMappable() && !Mapping.GetMappingName().IsNone())
		{
			MappingNames.AddUnique(Mapping.GetMappingName());
		}
	}
	if (MappingNames.Num() == 0)
	{
		UE_LOG(LogInfiniteHorror, Warning, TEXT("%s: %s has no player-mappable mappings; give them Player Mappable Key Settings."), *GetName(), *MappingContext->GetName());
	}

	for (const FName MappingName : MappingNames)
	{
		UInputBindingRowWidget* Row = CreateWidget<UInputBindingRowWidget>(this, RowClass);
		if (!Row)
		{
			continue;
		}

		Row->SetMappingName(MappingName);
		Row->OnKeyChosen().AddUObject(this, &UInputSettingsWidget::HandleKeyChosen);
		Row->OnResetRequested().AddUObject(this, &UInputSettingsWidget::HandleResetRequested);

		if (UVerticalBoxSlot* RowSlot = Cast<UVerticalBoxSlot>(RowContainer->AddChild(Row)))
		{
			RowSlot->SetPadding(RowPadding);
			RowSlot->SetHorizontalAlignment(HAlign_Fill);
		}
		Rows.Add(Row);
	}
}

void UInputSettingsWidget::RefreshRows()
{
	const UEnhancedInputUserSettings* Settings = InputRebinding::GetUserSettings(GetOwningLocalPlayer());
	if (!Settings)
	{
		return;
	}

	ECommonInputType InputType = ECommonInputType::MouseAndKeyboard;
	FName GamepadName;
	if (const UCommonInputSubsystem* InputSubsystem = UCommonInputSubsystem::Get(GetOwningLocalPlayer()))
	{
		InputType = InputSubsystem->GetCurrentInputType();
		GamepadName = InputSubsystem->GetCurrentGamepadName();
	}

	for (UInputBindingRowWidget* Row : Rows)
	{
		Row->Refresh(*Settings, InputType, GamepadName);
	}

	if (ResetAllButton)
	{
		const bool bAnyCustomized = Rows.ContainsByPredicate([](const UInputBindingRowWidget* Row)
		{
			return Row->GetBinding().IsValid() && Row->GetBinding().CurrentKey != Row->GetBinding().DefaultKey;
		});
		ResetAllButton->SetIsEnabled(bAnyCustomized);
	}
}

void UInputSettingsWidget::HandleInputMethodChanged(ECommonInputType NewInputType)
{
	RefreshRows();
}

void UInputSettingsWidget::HandleKeyChosen(UInputBindingRowWidget* Row, const FKey& Key)
{
	RequestBinding(Row, Row->GetBinding(), Key);
}

void UInputSettingsWidget::HandleResetRequested(UInputBindingRowWidget* Row)
{
	// Resetting is a rebind to the default key, so it gets the same conflict handling.
	RequestBinding(Row, Row->GetBinding(), Row->GetBinding().DefaultKey);
}

void UInputSettingsWidget::RequestBinding(UInputBindingRowWidget* Row, const FInputBindingRef& Target, const FKey& Key)
{
	LastEditedRow = Row;

	const UEnhancedInputUserSettings* Settings = InputRebinding::GetUserSettings(GetOwningLocalPlayer());
	if (!Settings || !Target.IsValid() || Target.CurrentKey == Key)
	{
		RefreshRows();
		return;
	}

	// Another action of this page already on the key, for the same device?
	FInputBindingRef Conflict;
	for (const UInputBindingRowWidget* Other : Rows)
	{
		if (Other == Row)
		{
			continue;
		}
		const FInputBindingRef OtherBinding = InputRebinding::FindBinding(*Settings, Other->GetMappingName(), Row->IsShowingGamepad());
		if (OtherBinding.IsValid() && OtherBinding.CurrentKey == Key)
		{
			Conflict = OtherBinding;
			break;
		}
	}

	if (!Conflict.IsValid())
	{
		ApplyBinding(Target, Key, FInputBindingRef(), true);
		return;
	}

	// A reserved key (the Menu action's Esc/Start) is never handed to another action; that one is left unbound instead.
	const bool bCanSwap = Target.CurrentKey.IsValid() && !InputRebinding::IsReservedKey(Target.CurrentKey);
	const FText Message = bCanSwap
		? FText::Format(LOCTEXT("SwapPrompt", "{0} is already used by {1}.\nSwap them, so {1} uses {2}?"),
			Key.GetDisplayName(false), Conflict.DisplayName, Target.CurrentKey.GetDisplayName(false))
		: FText::Format(LOCTEXT("TakePrompt", "{0} is already used by {1}.\nMove it here and leave {1} unbound?"),
			Key.GetDisplayName(false), Conflict.DisplayName);

	const bool bShown = ShowConfirmation(Message, LOCTEXT("SwapConfirm", "SWAP"),
		[this, Target, Key, Conflict](bool bConfirmed) { ApplyBinding(Target, Key, Conflict, bConfirmed); });
	if (!bShown)
	{
		// No dialog available: swapping is still better than binding one key to two actions.
		ApplyBinding(Target, Key, Conflict, true);
	}
}

void UInputSettingsWidget::ApplyBinding(FInputBindingRef Target, FKey Key, FInputBindingRef SwapWith, bool bConfirmed)
{
	UEnhancedInputUserSettings* Settings = InputRebinding::GetUserSettings(GetOwningLocalPlayer());
	if (bConfirmed && Settings)
	{
		// The other action takes this one's old key (or none), so no key ends up on two actions.
		if (SwapWith.IsValid())
		{
			const bool bCanSwap = Target.CurrentKey.IsValid() && !InputRebinding::IsReservedKey(Target.CurrentKey);
			InputRebinding::ApplyKey(*Settings, SwapWith, bCanSwap ? Target.CurrentKey : FKey());
		}
		InputRebinding::ApplyKey(*Settings, Target, Key);
	}

	CommitChanges();
}

void UInputSettingsWidget::HandleResetAllClicked()
{
	const bool bShown = ShowConfirmation(LOCTEXT("ResetAllPrompt", "Reset every control to its default key?"),
		LOCTEXT("ResetAllConfirm", "RESET"),
		[this](bool bConfirmed) { ApplyResetAll(bConfirmed); });
	if (!bShown)
	{
		ApplyResetAll(true);
	}
}

void UInputSettingsWidget::ApplyResetAll(bool bConfirmed)
{
	UEnhancedInputUserSettings* Settings = InputRebinding::GetUserSettings(GetOwningLocalPlayer());
	if (bConfirmed && Settings)
	{
		FGameplayTagContainer FailureReason;
		Settings->ResetKeyProfileIdToDefault(Settings->GetActiveKeyProfileId(), FailureReason);
		if (!FailureReason.IsEmpty())
		{
			UE_LOG(LogInfiniteHorror, Warning, TEXT("%s: Could not reset the key bindings: %s"), *GetName(), *FailureReason.ToStringSimple());
		}
	}

	LastEditedRow.Reset();
	CommitChanges();
}

void UInputSettingsWidget::CommitChanges()
{
	// MapPlayerKey already asks the input subsystem to rebuild its mappings; ApplySettings tells
	// anyone else listening that the bindings changed. Saving happens when the screen closes.
	if (UEnhancedInputUserSettings* Settings = InputRebinding::GetUserSettings(GetOwningLocalPlayer()))
	{
		Settings->ApplySettings();
	}
	RefreshRows();

	if (UWidget* FocusTarget = GetDesiredFocusTarget())
	{
		FocusTarget->SetFocus();
	}
}

bool UInputSettingsWidget::ShowConfirmation(const FText& Message, const FText& ConfirmLabel, TFunction<void(bool)> OnResult)
{
	USettingsScreenWidget* Screen = GetOwningScreen();
	UConfirmationDialogWidget* Dialog = Screen ? Cast<UConfirmationDialogWidget>(Screen->PushModal(ConfirmationDialogClass)) : nullptr;
	if (!Dialog)
	{
		UE_LOG(LogInfiniteHorror, Warning, TEXT("%s: Could not open the confirmation dialog (ConfirmationDialogClass unset, or the settings screen has no modal stack)."), *GetName());
		return false;
	}

	Dialog->Setup(Message, ConfirmLabel, LOCTEXT("ConfirmCancel", "CANCEL"),
		FOnConfirmationResult::CreateWeakLambda(this, [OnResult = MoveTemp(OnResult)](bool bConfirmed) { OnResult(bConfirmed); }));
	return true;
}

void UInputSettingsWidget::OnSettingsClosed()
{
	for (UInputBindingRowWidget* Row : Rows)
	{
		Row->CancelListening();
	}

	// Writes the player's keys to their Enhanced Input save slot.
	if (UEnhancedInputUserSettings* Settings = InputRebinding::GetUserSettings(GetOwningLocalPlayer()))
	{
		Settings->SaveSettings();
	}

	Super::OnSettingsClosed();
}

UWidget* UInputSettingsWidget::GetDesiredFocusTarget() const
{
	if (const UInputBindingRowWidget* Row = LastEditedRow.Get())
	{
		return Row->GetBindingButton();
	}
	return Rows.Num() > 0 ? Rows[0]->GetBindingButton() : nullptr;
}

#undef LOCTEXT_NAMESPACE
