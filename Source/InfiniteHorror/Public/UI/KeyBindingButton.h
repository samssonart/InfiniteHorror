// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "UI/MenuButton.h"
#include "CommonInputTypeEnum.h"
#include "InputCoreTypes.h"
#include "KeyBindingButton.generated.h"

class UImage;

/**
 * @brief Button that shows the key bound to an action, as the device's key icon when the CommonInput
 * controller data has one, otherwise as the key's name. While the binding listens for a new key it
 * stays in the selected state and shows ListeningText.
 */
UCLASS(Abstract, Blueprintable)
class INFINITEHORROR_API UKeyBindingButton : public UMenuButton
{
	GENERATED_BODY()

public:
	UKeyBindingButton(const FObjectInitializer& ObjectInitializer);

	/**
	 * @brief Shows a key. An invalid key shows UnboundText.
	 * @param Key The bound key.
	 * @param InputType Device whose controller data provides the icon.
	 * @param GamepadName Gamepad type whose icons to use, for gamepad keys.
	 */
	void SetKey(const FKey& Key, ECommonInputType InputType, FName GamepadName);

	/**
	 * @brief Enters or leaves the listening state: selected style and ListeningText while on.
	 */
	void SetListening(bool bListening);

protected:
	virtual void NativeOnInitialized() override;

	/** Re-applies the key display, since the base class restores the designer label here. */
	virtual void NativePreConstruct() override;

private:
	/** Shown while waiting for the player to press a key. */
	UPROPERTY(EditAnywhere, Category = "Key Binding")
	FText ListeningText;

	/** Shown when the action has no key for the current device. */
	UPROPERTY(EditAnywhere, Category = "Key Binding")
	FText UnboundText;

	/** Optional key icon. Must be named "KeyIcon" in the UMG designer. Hidden when no icon exists for the key. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> KeyIcon;

	FKey DisplayedKey;
	ECommonInputType DisplayedInputType = ECommonInputType::MouseAndKeyboard;
	FName DisplayedGamepadName;
	bool bIsListening = false;

	void UpdateDisplay();
};
