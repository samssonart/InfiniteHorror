// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "UI/SettingsSectionWidget.h"
#include "CommonInputTypeEnum.h"
#include "Player/InputRebinding.h"
#include "InputSettingsWidget.generated.h"

class UConfirmationDialogWidget;
class UEnhancedInputUserSettings;
class UInputBindingRowWidget;
class UInputMappingContext;
class UMenuButton;
class UPanelWidget;

/**
 * @brief Input page of the settings screen. Lists every player-mappable action of MappingContext,
 * one UInputBindingRowWidget each, showing the binding for the device the player is using.
 *
 * Rebinding goes through Enhanced Input's user settings (MapPlayerKey), which also save the keys.
 * A key already bound to another action offers to swap the two. Esc and gamepad Start are reserved
 * (see InputRebinding::IsReservedKey).
 */
UCLASS(Abstract, Blueprintable)
class INFINITEHORROR_API UInputSettingsWidget : public USettingsSectionWidget
{
	GENERATED_BODY()

public:
	UInputSettingsWidget(const FObjectInitializer& ObjectInitializer);

	virtual void RefreshFromSettings() override;
	virtual void OnSettingsClosed() override;
	virtual UWidget* GetDesiredFocusTarget() const override;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	UEnhancedInputUserSettings* GetUserSettings() const;
	void BuildRows(const UEnhancedInputUserSettings& Settings);
	void RefreshRows();

	void HandleInputMethodChanged(ECommonInputType NewInputType);
	void HandleKeyChosen(UInputBindingRowWidget* Row, const FKey& Key);
	void HandleResetRequested(UInputBindingRowWidget* Row);
	void HandleResetAllClicked();

	/** Binds Key to Target, swapping with whichever other action already uses it (after asking). */
	void RequestBinding(UInputBindingRowWidget* Row, const FInputBindingRef& Target, const FKey& Key);
	void ApplyBinding(FInputBindingRef Target, FKey Key, FInputBindingRef SwapWith, bool bConfirmed);
	void ApplyResetAll(bool bConfirmed);

	/** Applies the changes to the active mappings and updates the page. */
	void CommitChanges();

	/**
	 * @brief Opens a yes/no dialog over the settings screen.
	 * @return False if no dialog could be shown, in which case the caller decides what to do.
	 */
	bool ShowConfirmation(const FText& Message, const FText& ConfirmLabel, TFunction<void(bool)> OnResult);

	/** Context whose player-mappable mappings are listed. Each needs Player Mappable Key Settings with a unique name. */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> MappingContext;

	/** Widget class created for each action. */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TSubclassOf<UInputBindingRowWidget> RowClass;

	/** Dialog used to offer a swap and to confirm resetting everything. */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TSubclassOf<UConfirmationDialogWidget> ConfirmationDialogClass;

	/** Spacing around each row. Applied when the container is a vertical box. */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	FMargin RowPadding = FMargin(0.0f, 4.0f);

	/* Panel the rows are added to; bound by name from the UMG designer. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> RowContainer;

	/* Optional button that resets every binding to its default. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UMenuButton> ResetAllButton;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInputBindingRowWidget>> Rows;

	/** Row the player last rebound, so focus returns to it after a dialog. */
	TWeakObjectPtr<UInputBindingRowWidget> LastEditedRow;

	FDelegateHandle InputMethodChangedHandle;
};
