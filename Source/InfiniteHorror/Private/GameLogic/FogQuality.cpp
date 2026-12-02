// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.


#include "GameLogic/FogQuality.h"
#include "HAL/IConsoleManager.h"

const TCHAR* const FogQuality::ConsoleVariableName = TEXT("ih.FogQuality");

namespace
{
	int32 GFogQuality = FogQuality::Low;

	void HandleFogQualityChanged(IConsoleVariable*)
	{
		FogQuality::ApplyRendererSettings();
		FogQuality::OnChanged().Broadcast();
	}

	FAutoConsoleVariableRef CVarFogQuality(
		FogQuality::ConsoleVariableName,
		GFogQuality,
		TEXT("Fog quality. 0: Low, post-process fog. 1: Medium, 2: High, 3: Epic: volumetric fog with a finer grid at each level.\n")
		TEXT("Owns r.VolumetricFog and its grid; set from the shadow quality preset until the player picks a level."),
		FConsoleVariableDelegate::CreateStatic(&HandleFogQualityChanged),
		ECVF_Scalability);

	/** Volumetric fog grid per level from Medium up: the engine's High, Epic and Cinematic shadow presets. */
	struct FVolumetricFogTier
	{
		int32 GridPixelSize;
		int32 GridSizeZ;
		int32 HistoryMissSupersampleCount;
	};
	constexpr FVolumetricFogTier VolumetricFogTiers[] = {
		{ 16, 64, 4 },	// Medium
		{ 8, 128, 4 },	// High
		{ 4, 128, 16 },	// Epic
	};
	static_assert(UE_ARRAY_COUNT(VolumetricFogTiers) == FogQuality::Count - 1, "One tier per volumetric level.");

	void SetRendererVariable(const TCHAR* Name, int32 Value)
	{
		if (IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			// Above the scalability presets, like the page's other graphics console variables. A value set from
			// the console or command line still wins (the engine logs that this write was ignored).
			Variable->Set(Value, ECVF_SetByGameOverride);
		}
	}
}

int32 FogQuality::Get()
{
	return FMath::Clamp(GFogQuality, Low, Count - 1);
}

void FogQuality::ApplyRendererSettings()
{
	const int32 Level = Get();
	SetRendererVariable(TEXT("r.VolumetricFog"), UsesVolumetricFog(Level) ? 1 : 0);
	if (UsesVolumetricFog(Level))
	{
		const FVolumetricFogTier& Tier = VolumetricFogTiers[Level - Medium];
		SetRendererVariable(TEXT("r.VolumetricFog.GridPixelSize"), Tier.GridPixelSize);
		SetRendererVariable(TEXT("r.VolumetricFog.GridSizeZ"), Tier.GridSizeZ);
		SetRendererVariable(TEXT("r.VolumetricFog.HistoryMissSupersampleCount"), Tier.HistoryMissSupersampleCount);
	}
}

FSimpleMulticastDelegate& FogQuality::OnChanged()
{
	static FSimpleMulticastDelegate Delegate;
	return Delegate;
}
