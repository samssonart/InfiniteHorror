// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.


#include "Player/InputRebinding.h"
#include "InfiniteHorrorLog.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "Engine/LocalPlayer.h"
#include "GameplayTagContainer.h"

namespace InputRebinding
{
	bool IsReservedKey(const FKey& Key)
	{
		// Esc and gamepad Start are the pause/back keys. The player controller keeps them working
		// for the pause menu whatever the Menu action is mapped to.
		return Key == EKeys::Escape || Key == EKeys::Gamepad_Special_Right;
	}

	bool CanBindKey(const FKey& Key, bool bGamepad)
	{
		if (!Key.IsValid() || IsReservedKey(Key) || Key.IsGamepadKey() != bGamepad)
		{
			return false;
		}
		if (Key.IsAnalog() || Key.IsTouch() || Key.IsGesture())
		{
			return false;
		}

		// Stick directions arrive as digital key events while the stick moves; binding one by
		// accident is far more likely than wanting it.
		static const FKey StickDirections[] = {
			EKeys::Gamepad_LeftStick_Up, EKeys::Gamepad_LeftStick_Down, EKeys::Gamepad_LeftStick_Left, EKeys::Gamepad_LeftStick_Right,
			EKeys::Gamepad_RightStick_Up, EKeys::Gamepad_RightStick_Down, EKeys::Gamepad_RightStick_Left, EKeys::Gamepad_RightStick_Right,
		};
		for (const FKey& Direction : StickDirections)
		{
			if (Key == Direction)
			{
				return false;
			}
		}
		return true;
	}

	UEnhancedInputUserSettings* GetUserSettings(const ULocalPlayer* LocalPlayer)
	{
		const UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);
		return Subsystem ? Subsystem->GetUserSettings() : nullptr;
	}

	UEnhancedInputUserSettings* RegisterMappingContext(const ULocalPlayer* LocalPlayer, const UInputMappingContext* MappingContext)
	{
		UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);
		UEnhancedInputUserSettings* Settings = Subsystem ? Subsystem->GetUserSettings() : nullptr;
		if (!Settings)
		{
			UE_LOG(LogInfiniteHorror, Warning, TEXT("Enhanced Input user settings are unavailable; enable bEnableUserSettings under Project Settings > Enhanced Input to allow key rebinding."));
			return nullptr;
		}

		if (MappingContext && !Settings->IsMappingContextRegistered(MappingContext))
		{
			Settings->RegisterInputMappingContext(MappingContext);
			Subsystem->RequestRebuildControlMappings();
		}
		return Settings;
	}

	FInputBindingRef FindBinding(const UEnhancedInputUserSettings& Settings, FName MappingName, bool bGamepad)
	{
		FInputBindingRef Result;
		for (const FPlayerKeyMapping& Mapping : Settings.FindMappingsInRow(MappingName))
		{
			const FKey& DeviceKey = Mapping.GetDefaultKey().IsValid() ? Mapping.GetDefaultKey() : Mapping.GetCurrentKey();
			if (!DeviceKey.IsValid() || DeviceKey.IsGamepadKey() != bGamepad)
			{
				continue;
			}

			// Several mappings for one device: show and rebind the lowest slot.
			if (!Result.IsValid() || Mapping.GetSlot() < Result.Slot)
			{
				Result.MappingName = MappingName;
				Result.Slot = Mapping.GetSlot();
				Result.HardwareDeviceId = Mapping.GetHardwareDeviceId().HardwareDeviceIdentifier;
				Result.CurrentKey = Mapping.GetCurrentKey();
				Result.DefaultKey = Mapping.GetDefaultKey();
				Result.DisplayName = Mapping.GetDisplayName();
			}
		}
		return Result;
	}

	bool ApplyKey(UEnhancedInputUserSettings& Settings, const FInputBindingRef& Binding, const FKey& NewKey)
	{
		if (!Binding.IsValid())
		{
			return false;
		}

		FMapPlayerKeyArgs Args;
		Args.MappingName = Binding.MappingName;
		Args.Slot = Binding.Slot;
		Args.HardwareDeviceId = Binding.HardwareDeviceId;
		Args.NewKey = NewKey;

		// An invalid NewKey leaves the action unbound. MapPlayerKey stores it as is; UnMapPlayerKey would
		// instead reset the mapping to its default key, which may be the very key just taken from it.
		FGameplayTagContainer FailureReason;
		Settings.MapPlayerKey(Args, FailureReason);

		if (!FailureReason.IsEmpty())
		{
			UE_LOG(LogInfiniteHorror, Warning, TEXT("Could not bind %s to '%s': %s"), *NewKey.ToString(), *Binding.MappingName.ToString(), *FailureReason.ToStringSimple());
			return false;
		}
		return true;
	}
}
