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

protected:
	UPROPERTY(config, EditAnywhere, BlueprintReadWrite, Category = "Difficulty")
	EDifficulty GameDifficulty;
};

