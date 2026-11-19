// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.


#include "UI/InputBindingRowWidget.h"
#include "UI/KeyBindingButton.h"
#include "UI/MenuButton.h"
#include "KeyCaptureInputProcessor.h"
#include "CommonTextBlock.h"

void UInputBindingRowWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	BindingButton->OnClicked().AddUObject(this, &UInputBindingRowWidget::HandleBindingClicked);
	if (ResetButton)
	{
		ResetButton->OnClicked().AddUObject(this, &UInputBindingRowWidget::HandleResetClicked);
	}
}

void UInputBindingRowWidget::NativeDestruct()
{
	CancelListening();
	Super::NativeDestruct();
}

void UInputBindingRowWidget::Refresh(const UEnhancedInputUserSettings& Settings, ECommonInputType InputType, FName GamepadName)
{
	if (bListening)
	{
		return;
	}

	bShowingGamepad = InputType == ECommonInputType::Gamepad;
	Binding = InputRebinding::FindBinding(Settings, MappingName, bShowingGamepad);

	// The display name lives on every device's mapping; fall back to the other device's if this one has none.
	FText DisplayName = Binding.DisplayName;
	if (DisplayName.IsEmpty())
	{
		DisplayName = InputRebinding::FindBinding(Settings, MappingName, !bShowingGamepad).DisplayName;
	}
	ActionNameText->SetText(DisplayName.IsEmpty() ? FText::FromName(MappingName) : DisplayName);

	// Keyboard and mouse share one device, so touch shows the keyboard/mouse binding and icons.
	const ECommonInputType IconInputType = bShowingGamepad ? ECommonInputType::Gamepad : ECommonInputType::MouseAndKeyboard;
	BindingButton->SetKey(Binding.CurrentKey, IconInputType, GamepadName);

	// No mapping for this device in the mapping context: nothing to rebind.
	BindingButton->SetIsEnabled(Binding.IsValid());
	if (ResetButton)
	{
		ResetButton->SetIsEnabled(Binding.IsValid() && Binding.CurrentKey != Binding.DefaultKey);
	}
}

void UInputBindingRowWidget::HandleBindingClicked()
{
	if (bListening || !Binding.IsValid())
	{
		return;
	}

	if (!KeyCapture)
	{
		KeyCapture = MakeShared<FKeyCaptureInputProcessor>();
		KeyCapture->OnKeyPressed.BindUObject(this, &UInputBindingRowWidget::HandleCapturedKey);
	}

	// The click that got here has already been released, so the next press is the player's choice.
	bListening = true;
	BindingButton->SetListening(true);
	KeyCapture->Start();
}

void UInputBindingRowWidget::HandleCapturedKey(const FKey& Key)
{
	if (InputRebinding::IsReservedKey(Key))
	{
		// Esc / gamepad Start cancel and can never be bound.
		EndListening(Key);
		return;
	}

	if (!InputRebinding::CanBindKey(Key, bShowingGamepad))
	{
		// The other device's keys, stick directions and the like: keep waiting.
		return;
	}

	EndListening(Key);
	KeyChosenEvent.Broadcast(this, Key);
}

void UInputBindingRowWidget::EndListening(const FKey& KeyToRelease)
{
	bListening = false;
	BindingButton->SetListening(false);
	if (KeyCapture)
	{
		// Keep swallowing input until the chosen key is let go, so its release doesn't reach the
		// menu or the game (the torch, for one, toggles on release).
		KeyCapture->FinishAfterRelease(KeyToRelease);
	}
}

void UInputBindingRowWidget::CancelListening()
{
	if (KeyCapture)
	{
		KeyCapture->Stop();
	}
	if (bListening)
	{
		bListening = false;
		BindingButton->SetListening(false);
	}
}

void UInputBindingRowWidget::HandleResetClicked()
{
	if (!bListening && Binding.IsValid())
	{
		ResetRequestedEvent.Broadcast(this);
	}
}
