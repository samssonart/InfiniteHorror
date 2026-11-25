// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "GraphicsSettingRowWidget.generated.h"

class UCommonRotator;
class UCommonTextBlock;
class UGraphicsSettingOption;
struct FGraphicsSettingsState;

/**
 * @brief One line of the graphics settings page: the option's name and a left/right selector with its
 * choices. Works for any UGraphicsSettingOption; the page tells it when the pending state changes.
 */
UCLASS(Abstract, Blueprintable)
class INFINITEHORROR_API UGraphicsSettingRowWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	DECLARE_EVENT_TwoParams(UGraphicsSettingRowWidget, FOnChoiceSelected, UGraphicsSettingRowWidget* /*Row*/, int32 /*Index*/);

	void SetOption(UGraphicsSettingOption* InOption);
	UGraphicsSettingOption* GetOption() const { return Option; }

	/** Updates the choices and selection from State, and hides the row when the option doesn't apply to it. */
	void Refresh(const FGraphicsSettingsState& State);

	/** The selector, for focus. */
	UCommonRotator* GetRotator() const { return OptionRotator; }

	/** Fired when the player picks a choice. */
	FOnChoiceSelected& OnChoiceSelected() { return ChoiceSelectedEvent; }

protected:
	virtual void NativeOnInitialized() override;

private:
	void HandleRotated(int32 Index, bool bFromNavigation);
	void HandleRotatorClicked();

	/** Must be named "OptionNameText" in the UMG designer. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonTextBlock> OptionNameText;

	/** Must be named "OptionRotator" in the UMG designer. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonRotator> OptionRotator;

	UPROPERTY(Transient)
	TObjectPtr<UGraphicsSettingOption> Option;

	/** Labels currently in the rotator, so they're only rebuilt when they change. */
	TArray<FString> ShownLabels;

	FOnChoiceSelected ChoiceSelectedEvent;
};
