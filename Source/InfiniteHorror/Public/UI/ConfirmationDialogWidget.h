// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "Containers/Ticker.h"
#include "ConfirmationDialogWidget.generated.h"

class UCommonTextBlock;
class UMenuButton;

/** Called once when the dialog closes: true if the player confirmed, false otherwise. */
DECLARE_DELEGATE_OneParam(FOnConfirmationResult, bool /*bConfirmed*/);

/**
 * @brief Modal yes/no dialog. Push it onto a modal stack (UButtonMenuWidget::PushModal) so it draws
 * over the screen that opened it, then call Setup. Back (Esc / gamepad B) and any other way of
 * closing it count as cancelling.
 */
UCLASS(Abstract, Blueprintable)
class INFINITEHORROR_API UConfirmationDialogWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	UConfirmationDialogWidget(const FObjectInitializer& ObjectInitializer);

	/**
	 * @brief Sets the dialog's text and the callback that receives the player's choice. Replaces
	 * any earlier callback, so a pooled dialog instance can be reused safely.
	 * @param Message The question shown to the player.
	 * @param ConfirmLabel Text on the confirm button.
	 * @param CancelLabel Text on the cancel button.
	 * @param OnResult Called once when the dialog closes.
	 */
	void Setup(const FText& Message, const FText& ConfirmLabel, const FText& CancelLabel, FOnConfirmationResult OnResult);

	/**
	 * @brief Cancels the dialog automatically after a delay, showing the time left. Call after Setup.
	 * Counts real time, so it also runs while the game is paused.
	 * @param Seconds Time before the dialog cancels itself.
	 * @param MessageFormat Replaces the message; {Seconds} is replaced by the whole seconds left.
	 */
	void StartCountdown(float Seconds, const FText& MessageFormat);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeOnDeactivated() override;
	virtual UWidget* NativeGetDesiredFocusTarget() const override;

private:
	void HandleConfirmClicked();
	void HandleCancelClicked();

	/** Closes the dialog and reports the result. Does nothing if the result was already reported. */
	void Close(bool bConfirmed);

	void StopCountdown();
	bool TickCountdown(float DeltaTime);
	void UpdateCountdownText();

	/** Text block showing the question. Must be named "MessageText" in the UMG designer. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonTextBlock> MessageText;

	/** Must be named "ConfirmButton" in the UMG designer. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UMenuButton> ConfirmButton;

	/** Must be named "CancelButton" in the UMG designer. Receives focus when the dialog opens. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UMenuButton> CancelButton;

	FOnConfirmationResult ResultDelegate;

	FText CountdownFormat;
	float CountdownRemaining = 0.0f;
	FTSTicker::FDelegateHandle CountdownTickerHandle;
};
