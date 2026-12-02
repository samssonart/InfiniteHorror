// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.

#pragma once

#include "CoreMinimal.h"

/**
 * @brief The fog quality setting, stored in the console variable ih.FogQuality.
 *
 * Low uses the game's post-process fog. Medium and up use UE's volumetric fog on the height fog instead.
 *
 * The engine ties volumetric fog to shadow quality (BaseScalability.ini [ShadowQuality@N]). This setting
 * owns it instead: changing ih.FogQuality sets r.VolumetricFog and its grid at game-override priority, so the shadow 
 * presets no longer change it. Before the player picks a fog quality, DefaultScalability.ini sets ih.FogQuality from the 
 * shadow level, matching the engine's choices. A pick is saved with the other graphics console variables.
 */
namespace FogQuality
{
	INFINITEHORROR_API extern const TCHAR* const ConsoleVariableName;

	constexpr int32 Low = 0;
	constexpr int32 Medium = 1;
	constexpr int32 High = 2;
	constexpr int32 Epic = 3;
	constexpr int32 Count = 4;

	/** The current level, clamped to [Low, Epic]. */
	INFINITEHORROR_API int32 Get();

	/** Whether a level uses volumetric fog rather than the post-process fog. */
	inline bool UsesVolumetricFog(int32 Level) { return Level > Low; }

	/**
	 * @brief Sets the volumetric fog console variables for the current level. Runs whenever ih.FogQuality is
	 * set; call it directly where the setting might not have been set yet (it's idempotent).
	 */
	INFINITEHORROR_API void ApplyRendererSettings();

	/** Broadcast after ih.FogQuality is set (also when set to the same value) and the renderer settings follow it. */
	INFINITEHORROR_API FSimpleMulticastDelegate& OnChanged();
}
