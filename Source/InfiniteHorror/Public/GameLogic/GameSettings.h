// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "Player/DifficultyAbilitySystemComponent.h"
#include "GameSettings.generated.h"

/**
 * @brief Class is used to store the game settings
 */
UCLASS()
class INFINITEHORROR_API UGameSettings : public UGameUserSettings
{
	GENERATED_BODY()
	
public:

	/*
	 *@brief Constructor
	 */
	UGameSettings(const FObjectInitializer& ObjectInitializer);

	/**
	 * @brief The game's settings object. Available from startup, independent of any world or game mode.
	 * @return Null if GameUserSettingsClassName in DefaultEngine.ini is not this class.
	 */
	UFUNCTION(BlueprintPure, Category = "Settings", meta = (DisplayName = "Get Game Settings"))
	static UGameSettings* Get();

	/*
	* @brief Sets the game difficulty
	* @param NewValue The new difficulty value, as an enum
	*/
	UFUNCTION(BlueprintCallable)
	void SetGameDifficulty(EDifficulty NewValue);

	/*
	* @brief Gets the current game difficulty
	*/
	UFUNCTION(BlueprintCallable, Category = "Settings")
	EDifficulty GetCurrentDifficulty() const;

	/*
	* @brief Gets settings from file or default values
	*/
	void InitializeSettings();

	/**
	 * @brief Console variables the player switched from the graphics settings (for example
	 * r.DynamicGlobalIlluminationMethod), applied after the scalability groups.
	 */
	const TMap<FName, int32>& GetGraphicsConsoleVariables() const { return GraphicsConsoleVariables; }
	void SetGraphicsConsoleVariables(const TMap<FName, int32>& NewValues) { GraphicsConsoleVariables = NewValues; }

	/**
	 * @brief Applies resolution and non-resolution settings like ApplySettings, but doesn't save,
	 * so a display change can wait for the player to confirm it.
	 */
	void ApplySettingsWithoutSaving();

	virtual void ApplyNonResolutionSettings() override;

	/**
	 * @brief On first launch on a machine, runs UE's hardware benchmark and applies the quality levels it picks.
	 * @return True if the benchmark ran.
	 */
	bool RunFirstLaunchBenchmark();

protected:
	UPROPERTY(config, EditAnywhere, BlueprintReadWrite, Category = "Difficulty")
	EDifficulty GameDifficulty;

	/** Console variable name to the value the player chose. Variables not listed keep their project value. */
	UPROPERTY(config)
	TMap<FName, int32> GraphicsConsoleVariables;
};

