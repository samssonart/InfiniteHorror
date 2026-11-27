// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "UI/SettingsSectionWidget.h"
#include "GameLogic/GraphicsSettingsState.h"
#include "GraphicsSettingsWidget.generated.h"

class UConfirmationDialogWidget;
class UGameSettings;
class UGraphicsSettingOption;
class UGraphicsSettingRowWidget;
class UMenuButton;
class UPanelWidget;

/**
 * @brief Graphics page of the settings screen. One UGraphicsSettingRowWidget per option, editing a
 * pending copy of the settings that Apply writes and Revert throws away. Applying a resolution or window
 * mode change asks "Keep these settings?" and restores the previous ones if not confirmed in time.
 *
 * The rows come from Options, or from every built-in engine option this machine supports when Options
 * is left empty. Unsupported options (such as hardware ray tracing without a capable GPU) get no row.
 */
UCLASS(Abstract, Blueprintable)
class INFINITEHORROR_API UGraphicsSettingsWidget : public USettingsSectionWidget
{
	GENERATED_BODY()

public:
	UGraphicsSettingsWidget(const FObjectInitializer& ObjectInitializer);

	virtual void RefreshFromSettings() override;
	virtual UWidget* GetDesiredFocusTarget() const override;
	virtual bool HasPendingChanges() const override;
	virtual void DiscardPendingChanges() override;

	/** Writes the pending settings and applies them, asking for confirmation if the display mode changed. */
	UFUNCTION(BlueprintCallable, Category = "Graphics")
	void ApplyPendingChanges();

	/** Returns the pending settings to the applied ones. */
	UFUNCTION(BlueprintCallable, Category = "Graphics")
	void RevertPendingChanges();

protected:
	virtual void NativeOnInitialized() override;

private:
	void BuildRows();
	void RefreshRows();
	void HandleChoiceSelected(UGraphicsSettingRowWidget* Row, int32 Index);
	void HandleKeepSettingsResult(bool bKeep, FGraphicsSettingsState PreviousState);

	/** Applies the settings without saving; saving waits until a display change is confirmed. */
	void ApplyToGame(UGameSettings& Settings, const FGraphicsSettingsState& State);

	/**
	 * Options shown on the page, in order. Leave empty to use every built-in engine option this
	 * machine supports (UGraphicsSettingOption::CreateDefaultOptions).
	 */
	UPROPERTY(EditDefaultsOnly, Instanced, Category = "Graphics")
	TArray<TObjectPtr<UGraphicsSettingOption>> Options;

	/** Widget class created for each option. */
	UPROPERTY(EditDefaultsOnly, Category = "Graphics")
	TSubclassOf<UGraphicsSettingRowWidget> RowClass;

	/** Dialog used for "Keep these settings?". Required: without it, resolution and window mode changes aren't applied. */
	UPROPERTY(EditDefaultsOnly, Category = "Graphics")
	TSubclassOf<UConfirmationDialogWidget> ConfirmationDialogClass;

	/** Seconds before an unconfirmed resolution or window mode change is reverted. */
	UPROPERTY(EditDefaultsOnly, Category = "Graphics", meta = (ClampMin = "1"))
	float KeepSettingsSeconds = 15.0f;

	/** Spacing around each row. Applied when the container is a vertical box or scroll box. */
	UPROPERTY(EditDefaultsOnly, Category = "Graphics")
	FMargin RowPadding = FMargin(0.0f, 4.0f);

	/* Panel the rows are added to (a vertical box, or a scroll box for long lists); bound by name. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> RowContainer;

	/* Optional; enabled while there are pending changes. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UMenuButton> ApplyButton;

	/* Optional; enabled while there are pending changes. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UMenuButton> RevertButton;

	/** Options in use: Options, or the default pool. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UGraphicsSettingOption>> ActiveOptions;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UGraphicsSettingRowWidget>> Rows;

	FGraphicsSettingsState AppliedState;
	FGraphicsSettingsState PendingState;

	/** A display change is waiting for the player to keep or revert it. */
	bool bAwaitingConfirmation = false;

	TWeakObjectPtr<UGraphicsSettingRowWidget> LastEditedRow;
};
