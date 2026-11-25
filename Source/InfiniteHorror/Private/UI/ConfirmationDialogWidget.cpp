// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.


#include "UI/ConfirmationDialogWidget.h"
#include "UI/MenuButton.h"
#include "CommonTextBlock.h"

UConfirmationDialogWidget::UConfirmationDialogWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// The back action closes the dialog, which counts as cancelling (see NativeOnDeactivated).
	bIsBackHandler = true;
}

void UConfirmationDialogWidget::Setup(const FText& Message, const FText& ConfirmLabel, const FText& CancelLabel, FOnConfirmationResult OnResult)
{
	MessageText->SetText(Message);
	ConfirmButton->SetButtonText(ConfirmLabel);
	CancelButton->SetButtonText(CancelLabel);
	ResultDelegate = MoveTemp(OnResult);

	// A pooled instance may still be counting down from its previous use.
	StopCountdown();
}

void UConfirmationDialogWidget::StartCountdown(float Seconds, const FText& MessageFormat)
{
	StopCountdown();
	CountdownFormat = MessageFormat;
	CountdownRemaining = FMath::Max(Seconds, 0.0f);
	UpdateCountdownText();
	CountdownTickerHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UConfirmationDialogWidget::TickCountdown));
}

void UConfirmationDialogWidget::StopCountdown()
{
	if (CountdownTickerHandle.IsValid())
	{
		FTSTicker::RemoveTicker(CountdownTickerHandle);
		CountdownTickerHandle.Reset();
	}
}

bool UConfirmationDialogWidget::TickCountdown(float DeltaTime)
{
	CountdownRemaining -= DeltaTime;
	if (CountdownRemaining <= 0.0f)
	{
		CountdownTickerHandle.Reset();
		// Running out of time counts as cancelling.
		Close(false);
		return false;
	}
	UpdateCountdownText();
	return true;
}

void UConfirmationDialogWidget::UpdateCountdownText()
{
	FFormatNamedArguments Args;
	Args.Add(TEXT("Seconds"), FMath::CeilToInt(CountdownRemaining));
	MessageText->SetText(FText::Format(CountdownFormat, Args));
}

void UConfirmationDialogWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	ConfirmButton->OnClicked().AddUObject(this, &UConfirmationDialogWidget::HandleConfirmClicked);
	CancelButton->OnClicked().AddUObject(this, &UConfirmationDialogWidget::HandleCancelClicked);
}

void UConfirmationDialogWidget::NativeOnDeactivated()
{
	Super::NativeOnDeactivated();

	// Closed without a choice (back action, the pause key, or the stack being cleared): cancel.
	Close(false);
}

UWidget* UConfirmationDialogWidget::NativeGetDesiredFocusTarget() const
{
	// Default to the safe choice so a stray accept press doesn't confirm.
	return CancelButton;
}

void UConfirmationDialogWidget::HandleConfirmClicked()
{
	Close(true);
}

void UConfirmationDialogWidget::HandleCancelClicked()
{
	Close(false);
}

void UConfirmationDialogWidget::Close(bool bConfirmed)
{
	StopCountdown();

	// Unbind before deactivating: deactivation calls back into Close, and the dialog instance may be
	// pooled and reused by its stack once it is released.
	FOnConfirmationResult Result = MoveTemp(ResultDelegate);
	ResultDelegate.Unbind();

	if (IsActivated())
	{
		DeactivateWidget();
	}

	Result.ExecuteIfBound(bConfirmed);
}
