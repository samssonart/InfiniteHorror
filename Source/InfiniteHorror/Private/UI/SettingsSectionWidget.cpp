// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.


#include "UI/SettingsSectionWidget.h"
#include "GameLogic/GameSettings.h"
#include "UI/SettingsScreenWidget.h"

void USettingsSectionWidget::RefreshFromSettings()
{
	BP_OnRefreshFromSettings();
}

void USettingsSectionWidget::SetOwningScreen(USettingsScreenWidget* InScreen)
{
	OwningScreen = InScreen;
}

USettingsScreenWidget* USettingsSectionWidget::GetOwningScreen() const
{
	return OwningScreen.Get();
}

void USettingsSectionWidget::OnSettingsClosed()
{
}

UWidget* USettingsSectionWidget::GetDesiredFocusTarget() const
{
	return nullptr;
}

UGameSettings* USettingsSectionWidget::GetGameSettings()
{
	return UGameSettings::Get();
}
