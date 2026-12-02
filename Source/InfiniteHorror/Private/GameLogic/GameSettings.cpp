// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.


#include "GameLogic/GameSettings.h"
#include "InfiniteHorrorLog.h"
#include "Engine/Engine.h"
#include "ComponentRecreateRenderStateContext.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"

UGameSettings::UGameSettings(const FObjectInitializer& ObjectInitializer)
{
	SetToDefaults();
}

UGameSettings* UGameSettings::Get()
{
	return GEngine ? Cast<UGameSettings>(GEngine->GetGameUserSettings()) : nullptr;
}

void UGameSettings::SetGameDifficulty(EDifficulty NewValue)
{
	if (NewValue == EDifficulty::None)
	{
		UE_LOG(LogInfiniteHorror, Warning, TEXT("Ignoring attempt to set the difficulty to None."));
		return;
	}
	GameDifficulty = NewValue;
}

EDifficulty UGameSettings::GetCurrentDifficulty() const
{
	return GameDifficulty;
}

void UGameSettings::InitializeSettings()
{
	// Try to load from file
	LoadSettings();
	
	if (GameDifficulty == EDifficulty::None)
	{
		UE_LOG(LogInfiniteHorror, Warning, TEXT("GameSettings difficulty not set!"));
		// If not set, use default value
		GameDifficulty = EDifficulty::Medium;
	}

	// Save the settings to file
	ApplySettings(false);
}



bool UGameSettings::RunFirstLaunchBenchmark()
{
	// The result is saved with the settings, and reset to -1 when they are (SetToDefaults, or a settings
	// version bump), so this runs once per machine.
	if (GetLastGPUBenchmarkResult() >= 0.0f || GIsEditor || IsRunningDedicatedServer() || FApp::IsUnattended())
	{
		return false;
	}

	UE_LOG(LogInfiniteHorror, Log, TEXT("First launch: running the hardware benchmark to pick the graphics quality."));
	RunHardwareBenchmark();
	// Applies the levels and saves them, so the next launch skips this.
	ApplyHardwareBenchmarkResults();

	UE_LOG(LogInfiniteHorror, Log, TEXT("Benchmark: CPU %.1f, GPU %.1f -> overall quality %d (-1 means mixed)."),
		GetLastCPUBenchmarkResult(), GetLastGPUBenchmarkResult(), ScalabilityQuality.GetSingleQualityLevel());
	return true;
}

void UGameSettings::ApplySettingsWithoutSaving()
{
	{
		// Same as ApplySettings: one render state recreate for all the changed console variables.
		FGlobalComponentRecreateRenderStateContext Context;
		ApplyResolutionSettings(false);
		ApplyNonResolutionSettings();
	}
	RequestUIUpdate();
}

void UGameSettings::ApplyNonResolutionSettings()
{
	Super::ApplyNonResolutionSettings();

	// After the scalability groups, and at game-override priority: these hard switches are usually also
	// set in the project settings ([/Script/Engine.RendererSettings], applied at SetByProjectSetting),
	// which would silently reject a SetByGameSetting write. Console, command line and ConsoleVariables.ini
	// still win, so developers can override them while testing.
	bool bSetAny = false;
	for (const TPair<FName, int32>& Entry : GraphicsConsoleVariables)
	{
		if (IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(*Entry.Key.ToString()))
		{
			Variable->Set(Entry.Value, ECVF_SetByGameOverride);
			bSetAny = true;
		}
		else
		{
			UE_LOG(LogInfiniteHorror, Warning, TEXT("Graphics setting refers to unknown console variable '%s'."), *Entry.Key.ToString());
		}
	}

	// The base class already ran the sinks; run them again so these take effect now, inside the caller's
	// render state recreate, rather than at the start of the next frame.
	if (bSetAny)
	{
		IConsoleManager::Get().CallAllConsoleVariableSinks();
	}
}
