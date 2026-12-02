// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.


#include "GameLogic/SettingsStartupSubsystem.h"
#include "GameLogic/GameSettings.h"

void USettingsStartupSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (UGameSettings* Settings = UGameSettings::Get())
	{
		Settings->RunFirstLaunchBenchmark();
	}
}
