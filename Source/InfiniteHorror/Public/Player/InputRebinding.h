// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "UserSettings/EnhancedInputUserSettings.h"

class UEnhancedInputUserSettings;
class UInputMappingContext;
class ULocalPlayer;

/**
 * @brief One player-mappable key binding for one device kind (keyboard/mouse or gamepad), copied
 * by value so it stays valid across an asynchronous step such as a confirmation dialog.
 */
struct FInputBindingRef
{
	FName MappingName;
	EPlayerMappableKeySlot Slot = EPlayerMappableKeySlot::Unspecified;
	FName HardwareDeviceId;
	FKey CurrentKey;
	FKey DefaultKey;
	FText DisplayName;

	bool IsValid() const { return !MappingName.IsNone() && Slot != EPlayerMappableKeySlot::Unspecified; }
};

/**
 * @brief Shared rules for player key rebinding, used by the input settings page and the player controller.
 */
namespace InputRebinding
{
	/**
	 * @brief Keys that always open/close menus and can never be assigned to an action, so a player
	 * cannot lock themselves out of the menus. Pressing one while listening for a key cancels.
	 */
	INFINITEHORROR_API bool IsReservedKey(const FKey& Key);

	/**
	 * @brief Whether Key may be bound to an action for the given device kind. Rejects reserved keys,
	 * keys of the other device, analog axes, stick directions, touch and gestures.
	 */
	INFINITEHORROR_API bool CanBindKey(const FKey& Key, bool bGamepad);

	/**
	 * @brief The Enhanced Input user settings for a local player, or null if user settings are
	 * disabled (bEnableUserSettings in Project Settings > Enhanced Input).
	 */
	INFINITEHORROR_API UEnhancedInputUserSettings* GetUserSettings(const ULocalPlayer* LocalPlayer);

	/**
	 * @brief Registers a mapping context's player-mappable keys with the user settings (once) and
	 * rebuilds the active mappings so saved custom keys take effect.
	 * @return The user settings, or null if they are unavailable.
	 */
	INFINITEHORROR_API UEnhancedInputUserSettings* RegisterMappingContext(const ULocalPlayer* LocalPlayer, const UInputMappingContext* MappingContext);

	/**
	 * @brief Finds the binding of a mapping row for one device kind. The device is decided by the
	 * mapping's default key, so it works however the mappings are ordered in the context.
	 * @return An invalid ref if the row has no mapping for that device.
	 */
	INFINITEHORROR_API FInputBindingRef FindBinding(const UEnhancedInputUserSettings& Settings, FName MappingName, bool bGamepad);

	/**
	 * @brief Sets a binding's key, or clears it when NewKey is invalid.
	 * @return True if the user settings accepted the change.
	 */
	INFINITEHORROR_API bool ApplyKey(UEnhancedInputUserSettings& Settings, const FInputBindingRef& Binding, const FKey& NewKey);
}
