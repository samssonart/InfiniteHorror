// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.


#include "UI/SettingsSectionWidget.h"
#include "GameLogic/GameSettings.h"

void USettingsSectionWidget::RefreshFromSettings()
{
	BP_OnRefreshFromSettings();
}

UWidget* USettingsSectionWidget::GetDesiredFocusTarget() const
{
	return nullptr;
}

UGameSettings* USettingsSectionWidget::GetGameSettings()
{
	return UGameSettings::Get();
}
