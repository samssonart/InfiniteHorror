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
