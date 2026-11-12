// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "UI/SettingsSectionWidget.h"
#include "Player/DifficultyAbilitySystemComponent.h"
#include "GameplaySettingsWidget.generated.h"

class UCommonRotator;
class UCommonTextBlock;

/**
 * @brief Gameplay page of the settings screen. Currently, holds the difficulty selector.
 */
UCLASS(Abstract, Blueprintable)
class INFINITEHORROR_API UGameplaySettingsWidget : public USettingsSectionWidget
{
	GENERATED_BODY()

public:
	UGameplaySettingsWidget(const FObjectInitializer& ObjectInitializer);

	virtual void RefreshFromSettings() override;
	virtual UWidget* GetDesiredFocusTarget() const override;

protected:
	virtual void NativeOnInitialized() override;

private:
	void HandleDifficultyRotated(int32 Index, bool bFromNavigation);
	void HandleDifficultyClicked();
	static EDifficulty IndexToDifficulty(int32 Index);
	static int32 DifficultyToIndex(EDifficulty Difficulty);

	/** Left/right selector for the difficulty. Must be named "DifficultyRotator" in the UMG designer. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonRotator> DifficultyRotator;

	/** Optional note shown while a run is in progress, since the difficulty is applied when a run starts. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> DifficultyNote;
};
