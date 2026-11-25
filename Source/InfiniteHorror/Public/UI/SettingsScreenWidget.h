// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "SettingsScreenWidget.generated.h"

class UCommonActivatableWidgetStack;
class UConfirmationDialogWidget;
class UCommonButtonBase;
class UCommonButtonGroupBase;
class UMenuButton;
class UPanelWidget;
class UWidgetSwitcher;
class USettingsSectionWidget;

/**
 * @brief Settings screen, opened from both the main menu and the pause menu. Every
 * USettingsSectionWidget placed in SectionSwitcher becomes a tab. Changes are saved when the
 * screen closes, which returns to whichever menu opened it.
 */
UCLASS(Abstract, Blueprintable)
class INFINITEHORROR_API USettingsScreenWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	USettingsScreenWidget(const FObjectInitializer& ObjectInitializer);

	/**
	 * @brief Saves the settings and returns to the previous menu.
	 */
	UFUNCTION(BlueprintCallable, Category = "Settings")
	void CloseSettings();

	/**
	 * @brief Unset on purpose: keeps the input config of the menu that opened the screen. That is
	 * menu-only input from the main menu, and UI + game input from the pause menu, so the pause key
	 * can still go back.
	 */
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;

	/**
	 * @brief Sets the stack that dialogs opened from this screen are pushed onto. Called by whoever
	 * opens the screen (UButtonMenuWidget::PushScreen).
	 */
	void SetModalStack(UCommonActivatableWidgetStack* InModalStack);

	/**
	 * @brief Pushes a dialog onto the modal stack, so it draws over this screen while the screen stays visible.
	 * @return The opened dialog, or null if the class is unset or the screen has no modal stack.
	 */
	UCommonActivatableWidget* PushModal(TSubclassOf<UCommonActivatableWidget> DialogClass);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeOnActivated() override;
	virtual void NativeOnDeactivated() override;
	virtual UWidget* NativeGetDesiredFocusTarget() const override;

	/** The back action goes through CloseSettings, so unapplied changes are confirmed first. */
	virtual bool NativeOnHandleBackAction() override;

private:
	void BuildTabs();
	void ShowSection(int32 SectionIndex);
	void HandleTabSelected(UCommonButtonBase* Button, int32 ButtonIndex);
	void HandleDiscardResult(bool bDiscard);

	/** Widget class created for each section tab. */
	UPROPERTY(EditDefaultsOnly, Category = "Settings")
	TSubclassOf<UMenuButton> TabButtonClass;

	/* Holds the section pages; bound by name from the UMG designer. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidgetSwitcher> SectionSwitcher;

	/* Panel the generated tab buttons are added to; bound by name from the UMG designer. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> TabContainer;

	/** Asks whether to discard unapplied changes when the screen is closed. Without it they are discarded silently. */
	UPROPERTY(EditDefaultsOnly, Category = "Settings")
	TSubclassOf<UConfirmationDialogWidget> DiscardChangesDialogClass;

	/* Optional explicit back button, for mouse users. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UMenuButton> BackButton;

	UPROPERTY(Transient)
	TArray<TObjectPtr<USettingsSectionWidget>> Sections;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMenuButton>> TabButtons;

	UPROPERTY(Transient)
	TObjectPtr<UCommonButtonGroupBase> TabGroup;

	TWeakObjectPtr<UCommonActivatableWidgetStack> ModalStack;
};
