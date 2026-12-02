// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SettingsStartupSubsystem.generated.h"

/**
 * @brief Settings work that has to happen once at startup, before the first level: currently picking
 * the graphics quality from a hardware benchmark on the first launch (UGameSettings::RunFirstLaunchBenchmark).
 * Created automatically with the game instance; nothing needs to reference it.
 */
UCLASS()
class INFINITEHORROR_API USettingsStartupSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
};
