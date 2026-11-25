// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Scalability.h"
#include "GenericPlatform/GenericWindow.h"

class UGameSettings;

/**
 * @brief A copy of every graphics setting the settings screen edits. The graphics page edits a pending
 * copy and only writes it to UGameSettings on Apply, which also lets it restore an earlier copy when
 * the player doesn't confirm a display change.
 */
struct INFINITEHORROR_API FGraphicsSettingsState
{
	/** Scalability groups plus the resolution scale (ResolutionQuality). */
	Scalability::FQualityLevels Quality;

	FIntPoint Resolution = FIntPoint::ZeroValue;
	EWindowMode::Type WindowMode = EWindowMode::Fullscreen;
	bool bVSync = false;
	bool bDynamicResolution = false;

	/** 0 means unlimited. */
	float FrameRateLimit = 0.0f;

	/** Console variables set by the player (hard switches such as r.DynamicGlobalIlluminationMethod). */
	TMap<FName, int32> ConsoleVariables;

	/** Copies the settings currently stored in Settings. */
	static FGraphicsSettingsState Capture(const UGameSettings& Settings);

	/** Writes this state to Settings without applying or saving it. */
	void ApplyTo(UGameSettings& Settings) const;

	/** The player's value for a console variable, or its live value if the player never set it. */
	int32 GetConsoleVariable(FName Name) const;
	void SetConsoleVariable(FName Name, int32 Value) { ConsoleVariables.Add(Name, Value); }

	/**
	 * @brief Records the live value of every console variable Other sets and this state doesn't, so
	 * restoring this state also puts those variables back.
	 */
	void RecordLiveConsoleVariables(const FGraphicsSettingsState& Other);

	/** Whether going from Previous to this changes the display mode, which the player must confirm. */
	bool NeedsDisplayConfirmation(const FGraphicsSettingsState& Previous) const;

	/** Compares effective values: an unset console variable equals the same value set explicitly. */
	bool operator==(const FGraphicsSettingsState& Other) const;
	bool operator!=(const FGraphicsSettingsState& Other) const { return !(*this == Other); }

	/** Live value of a console variable, or 0 if it doesn't exist. */
	static int32 GetLiveConsoleVariable(FName Name);
};
