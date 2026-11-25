// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "SettingsSectionWidget.generated.h"

class UGameSettings;
class USettingsScreenWidget;

/**
 * @brief One page of the settings screen (Gameplay, Input, Graphics...). Place instances inside the
 * settings screen's SectionSwitcher; a tab button is generated for each one from SectionTitle.
 */
UCLASS(Abstract, Blueprintable)
class INFINITEHORROR_API USettingsSectionWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	/**
	 * @brief Label of this section's tab.
	 */
	const FText& GetSectionTitle() const { return SectionTitle; }

	/**
	 * @brief Updates every control from the current settings. Called each time the settings screen opens.
	 */
	virtual void RefreshFromSettings();

	/**
	 * @brief Called when the settings screen closes, just before the game settings are saved.
	 * Sections that save elsewhere (such as Enhanced Input's key bindings) save here.
	 */
	virtual void OnSettingsClosed();

	/**
	 * @brief Whether the section holds edits the player hasn't applied yet. Sections that edit a pending
	 * copy (with Apply/Revert) report them, so the screen can ask before closing.
	 */
	virtual bool HasPendingChanges() const { return false; }

	/** Throws away edits that weren't applied. */
	virtual void DiscardPendingChanges() {}

	/**
	 * @brief Set by the settings screen that holds this section.
	 */
	void SetOwningScreen(USettingsScreenWidget* InScreen);

	/**
	 * @brief Widget that receives focus when the section is shown, for keyboard and gamepad navigation.
	 */
	virtual UWidget* GetDesiredFocusTarget() const;

protected:
	/**
	 * @brief The game's settings object, or null if GameUserSettingsClassName is misconfigured.
	 */
	static UGameSettings* GetGameSettings();

	/**
	 * @brief The settings screen holding this section, for opening dialogs over it.
	 */
	USettingsScreenWidget* GetOwningScreen() const;

	/**
	 * @brief Blueprint hook that runs after RefreshFromSettings.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Settings", meta = (DisplayName = "On Refresh From Settings"))
	void BP_OnRefreshFromSettings();

	/** Label of this section's tab. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings")
	FText SectionTitle;

private:
	TWeakObjectPtr<USettingsScreenWidget> OwningScreen;
};
