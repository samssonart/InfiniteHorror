// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.


#include "UI/GraphicsSettingRowWidget.h"
#include "GameLogic/GraphicsSettingOptions.h"
#include "CommonRotator.h"
#include "CommonTextBlock.h"

void UGraphicsSettingRowWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	OptionRotator->OnRotatedEvent.AddUObject(this, &UGraphicsSettingRowWidget::HandleRotated);
	// As on the gameplay page: a click (mouse, or accept on keyboard/gamepad) also steps forward.
	OptionRotator->OnClicked().AddUObject(this, &UGraphicsSettingRowWidget::HandleRotatorClicked);
}

void UGraphicsSettingRowWidget::SetOption(UGraphicsSettingOption* InOption)
{
	Option = InOption;
	ShownLabels.Reset();
	OptionNameText->SetText(Option ? Option->GetDisplayName() : FText::GetEmpty());
}

void UGraphicsSettingRowWidget::Refresh(const FGraphicsSettingsState& State)
{
	if (!Option || !Option->IsRelevant(State))
	{
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	SetVisibility(ESlateVisibility::Visible);

	TArray<FText> Labels;
	Option->GetChoiceLabels(State, Labels);

	TArray<FString> LabelStrings;
	LabelStrings.Reserve(Labels.Num());
	for (const FText& Label : Labels)
	{
		LabelStrings.Add(Label.ToString());
	}
	if (LabelStrings != ShownLabels)
	{
		// Choices can depend on other options (resolutions on the window mode, "Custom" on the groups).
		OptionRotator->PopulateTextLabels(Labels);
		ShownLabels = MoveTemp(LabelStrings);
	}

	// SetSelectedItem doesn't fire OnRotatedEvent, so this doesn't loop back into HandleRotated.
	OptionRotator->SetSelectedItem(Option->GetSelectedIndex(State));
}

void UGraphicsSettingRowWidget::HandleRotated(int32 Index, bool /*bFromNavigation*/)
{
	ChoiceSelectedEvent.Broadcast(this, Index);
}

void UGraphicsSettingRowWidget::HandleRotatorClicked()
{
	OptionRotator->ShiftTextRight();
}
