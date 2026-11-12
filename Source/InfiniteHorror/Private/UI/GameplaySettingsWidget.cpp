// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.


#include "UI/GameplaySettingsWidget.h"
#include "GameLogic/GameSettings.h"
#include "GameLogic/GameModeManager.h"
#include "CommonRotator.h"
#include "CommonTextBlock.h"
#include "Engine/World.h"

namespace
{
	/** Selectable difficulties in rotator order. EDifficulty::None is not a choice. */
	constexpr EDifficulty SelectableDifficulties[] = { EDifficulty::Easy, EDifficulty::Medium, EDifficulty::Hard };
}

UGameplaySettingsWidget::UGameplaySettingsWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SectionTitle = NSLOCTEXT("Settings", "GameplaySection", "GAMEPLAY");
}

void UGameplaySettingsWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	TArray<FText> Labels;
	for (const EDifficulty Difficulty : SelectableDifficulties)
	{
		Labels.Add(StaticEnum<EDifficulty>()->GetDisplayNameTextByValue(static_cast<int64>(Difficulty)));
	}
	DifficultyRotator->PopulateTextLabels(Labels);
	DifficultyRotator->OnRotatedEvent.AddUObject(this, &UGameplaySettingsWidget::HandleDifficultyRotated);

	// CommonRotator only rotates on left/right navigation by default; let a click (mouse, or
	// accept on gamepad/keyboard) cycle forward through the options as well.
	DifficultyRotator->OnClicked().AddUObject(this, &UGameplaySettingsWidget::HandleDifficultyClicked);
}

void UGameplaySettingsWidget::HandleDifficultyClicked()
{
	DifficultyRotator->ShiftTextRight();
}

void UGameplaySettingsWidget::RefreshFromSettings()
{
	if (const UGameSettings* GameSettings = GetGameSettings())
	{
		DifficultyRotator->SetSelectedItem(DifficultyToIndex(GameSettings->GetCurrentDifficulty()));
	}

	if (DifficultyNote)
	{
		// The difficulty effect is applied when the player character is possessed, so a change made
		// from the pause menu only takes effect on the next run.
		const bool bRunInProgress = GetWorld() && GetWorld()->GetAuthGameMode<AGameModeManager>() != nullptr;
		DifficultyNote->SetVisibility(bRunInProgress ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	Super::RefreshFromSettings();
}

UWidget* UGameplaySettingsWidget::GetDesiredFocusTarget() const
{
	return DifficultyRotator;
}

void UGameplaySettingsWidget::HandleDifficultyRotated(int32 Index, bool /*bFromNavigation*/)
{
	// OnRotatedEvent only fires from ShiftTextLeft/Right (navigation, clicks, arrow buttons), never
	// from SetSelectedItem, so RefreshFromSettings does not loop back through here.
	if (UGameSettings* GameSettings = GetGameSettings())
	{
		GameSettings->SetGameDifficulty(IndexToDifficulty(Index));
	}
}

EDifficulty UGameplaySettingsWidget::IndexToDifficulty(int32 Index)
{
	return SelectableDifficulties[FMath::Clamp(Index, 0, static_cast<int32>(UE_ARRAY_COUNT(SelectableDifficulties)) - 1)];
}

int32 UGameplaySettingsWidget::DifficultyToIndex(EDifficulty Difficulty)
{
	for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(SelectableDifficulties)); ++Index)
	{
		if (SelectableDifficulties[Index] == Difficulty)
		{
			return Index;
		}
	}
	return DifficultyToIndex(EDifficulty::Medium);
}
