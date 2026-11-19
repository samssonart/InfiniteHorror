// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "CommonInputTypeEnum.h"
#include "Player/InputRebinding.h"
#include "InputBindingRowWidget.generated.h"

class FKeyCaptureInputProcessor;
class UCommonTextBlock;
class UEnhancedInputUserSettings;
class UKeyBindingButton;
class UMenuButton;

/**
 * @brief One line of the input settings page: the action's name and a button showing its key for the
 * device the player is using. Clicking the button listens for the next key (Esc or gamepad Start
 * cancels) and reports it to the page, which handles conflicts and applies it.
 */
UCLASS(Abstract, Blueprintable)
class INFINITEHORROR_API UInputBindingRowWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	DECLARE_EVENT_TwoParams(UInputBindingRowWidget, FOnKeyChosen, UInputBindingRowWidget* /*Row*/, const FKey& /*Key*/);
	DECLARE_EVENT_OneParam(UInputBindingRowWidget, FOnResetRequested, UInputBindingRowWidget* /*Row*/);

	/**
	 * @brief Sets which mapping row of the Enhanced Input user settings this line edits.
	 */
	void SetMappingName(FName InMappingName) { MappingName = InMappingName; }
	FName GetMappingName() const { return MappingName; }

	/**
	 * @brief Shows the current binding for the given device.
	 * @param Settings The player's Enhanced Input user settings.
	 * @param InputType The device the player is currently using.
	 * @param GamepadName The gamepad type, for its key icons.
	 */
	void Refresh(const UEnhancedInputUserSettings& Settings, ECommonInputType InputType, FName GamepadName);

	/** The binding shown by the last Refresh. Invalid if the action has no key for that device. */
	const FInputBindingRef& GetBinding() const { return Binding; }

	/** Whether the row shows (and rebinds) the gamepad binding rather than keyboard/mouse. */
	bool IsShowingGamepad() const { return bShowingGamepad; }

	/** Stops listening for a key, if it was, without changing the binding. */
	void CancelListening();

	bool IsListening() const { return bListening; }

	/** The binding button, for focus. */
	UKeyBindingButton* GetBindingButton() const { return BindingButton; }

	/** Fired when the player chose a new key for this binding. */
	FOnKeyChosen& OnKeyChosen() { return KeyChosenEvent; }

	/** Fired when the player asked to reset this binding to its default. */
	FOnResetRequested& OnResetRequested() { return ResetRequestedEvent; }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeDestruct() override;

private:
	void HandleBindingClicked();
	void HandleResetClicked();
	void HandleCapturedKey(const FKey& Key);
	void EndListening(const FKey& KeyToRelease);

	/** Text block with the action's name. Must be named "ActionNameText" in the UMG designer. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonTextBlock> ActionNameText;

	/** Shows the key and starts listening when clicked. Must be named "BindingButton" in the UMG designer. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UKeyBindingButton> BindingButton;

	/** Optional button that resets this action to its default key. Must be named "ResetButton". */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UMenuButton> ResetButton;

	FName MappingName;
	FInputBindingRef Binding;
	bool bShowingGamepad = false;
	bool bListening = false;

	TSharedPtr<FKeyCaptureInputProcessor> KeyCapture;

	FOnKeyChosen KeyChosenEvent;
	FOnResetRequested ResetRequestedEvent;
};
