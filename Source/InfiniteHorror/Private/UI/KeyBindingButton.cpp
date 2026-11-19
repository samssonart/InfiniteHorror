// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.


#include "UI/KeyBindingButton.h"
#include "CommonInputBaseTypes.h"
#include "Components/Image.h"

UKeyBindingButton::UKeyBindingButton(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ListeningText = NSLOCTEXT("Settings", "KeyBindingListening", "PRESS A KEY...");
	UnboundText = NSLOCTEXT("Settings", "KeyBindingUnbound", "---");
}

void UKeyBindingButton::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// Selection is driven only by SetListening; a click starts listening, which selects the button.
	// Staying interactable while selected keeps keyboard/gamepad focus on it during and after listening.
	SetIsSelectable(true);
	SetIsToggleable(false);
	SetIsInteractableWhenSelected(true);
}

void UKeyBindingButton::NativePreConstruct()
{
	Super::NativePreConstruct();
	if (!IsDesignTime())
	{
		UpdateDisplay();
	}
}

void UKeyBindingButton::SetKey(const FKey& Key, ECommonInputType InputType, FName GamepadName)
{
	DisplayedKey = Key;
	DisplayedInputType = InputType;
	DisplayedGamepadName = GamepadName;
	UpdateDisplay();
}

void UKeyBindingButton::SetListening(bool bListening)
{
	bIsListening = bListening;
	SetIsSelected(bListening, false);
	UpdateDisplay();
}

void UKeyBindingButton::UpdateDisplay()
{
	FSlateBrush KeyBrush;
	bool bHasIcon = false;
	if (!bIsListening && DisplayedKey.IsValid())
	{
		if (const UCommonInputPlatformSettings* PlatformSettings = UCommonInputPlatformSettings::Get())
		{
			bHasIcon = PlatformSettings->TryGetInputBrush(KeyBrush, DisplayedKey, DisplayedInputType, DisplayedGamepadName);
		}
	}

	if (KeyIcon)
	{
		if (bHasIcon)
		{
			KeyIcon->SetBrush(KeyBrush);
			KeyIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			KeyIcon->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (bIsListening)
	{
		SetButtonText(ListeningText);
	}
	else if (!DisplayedKey.IsValid())
	{
		SetButtonText(UnboundText);
	}
	else
	{
		// With an icon showing, the label is cleared rather than repeating the key name.
		SetButtonText(bHasIcon && KeyIcon ? FText::GetEmpty() : DisplayedKey.GetDisplayName(false));
	}
}
