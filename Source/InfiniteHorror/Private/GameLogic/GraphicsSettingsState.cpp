// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.


#include "GameLogic/GraphicsSettingsState.h"
#include "GameLogic/GameSettings.h"
#include "HAL/IConsoleManager.h"

FGraphicsSettingsState FGraphicsSettingsState::Capture(const UGameSettings& Settings)
{
	FGraphicsSettingsState State;
	State.Quality = Settings.ScalabilityQuality;
	State.Resolution = Settings.GetScreenResolution();
	State.WindowMode = Settings.GetFullscreenMode();
	State.bVSync = Settings.IsVSyncEnabled();
	State.bDynamicResolution = Settings.IsDynamicResolutionEnabled();
	State.FrameRateLimit = Settings.GetFrameRateLimit();
	State.ConsoleVariables = Settings.GetGraphicsConsoleVariables();
	return State;
}

void FGraphicsSettingsState::ApplyTo(UGameSettings& Settings) const
{
	Settings.ScalabilityQuality = Quality;
	Settings.SetScreenResolution(Resolution);
	Settings.SetFullscreenMode(WindowMode);
	Settings.SetVSyncEnabled(bVSync);
	Settings.SetDynamicResolutionEnabled(bDynamicResolution);
	Settings.SetFrameRateLimit(FrameRateLimit);
	Settings.SetGraphicsConsoleVariables(ConsoleVariables);
}

int32 FGraphicsSettingsState::GetLiveConsoleVariable(FName Name)
{
	const IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(*Name.ToString());
	return Variable ? Variable->GetInt() : 0;
}

int32 FGraphicsSettingsState::GetConsoleVariable(FName Name) const
{
	if (const int32* Value = ConsoleVariables.Find(Name))
	{
		return *Value;
	}
	return GetLiveConsoleVariable(Name);
}

void FGraphicsSettingsState::RecordLiveConsoleVariables(const FGraphicsSettingsState& Other)
{
	for (const TPair<FName, int32>& Entry : Other.ConsoleVariables)
	{
		if (!ConsoleVariables.Contains(Entry.Key))
		{
			ConsoleVariables.Add(Entry.Key, GetLiveConsoleVariable(Entry.Key));
		}
	}
}

bool FGraphicsSettingsState::NeedsDisplayConfirmation(const FGraphicsSettingsState& Previous) const
{
	return WindowMode != Previous.WindowMode || Resolution != Previous.Resolution;
}

bool FGraphicsSettingsState::operator==(const FGraphicsSettingsState& Other) const
{
	if (Quality != Other.Quality || Resolution != Other.Resolution || WindowMode != Other.WindowMode
		|| bVSync != Other.bVSync || bDynamicResolution != Other.bDynamicResolution
		|| !FMath::IsNearlyEqual(FrameRateLimit, Other.FrameRateLimit))
	{
		return false;
	}

	for (const TPair<FName, int32>& Entry : ConsoleVariables)
	{
		if (Other.GetConsoleVariable(Entry.Key) != Entry.Value)
		{
			return false;
		}
	}
	for (const TPair<FName, int32>& Entry : Other.ConsoleVariables)
	{
		if (GetConsoleVariable(Entry.Key) != Entry.Value)
		{
			return false;
		}
	}
	return true;
}
