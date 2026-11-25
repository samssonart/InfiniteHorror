// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.


#include "UI/SettingsScreenWidget.h"
#include "UI/SettingsSectionWidget.h"
#include "UI/MenuButton.h"
#include "UI/ConfirmationDialogWidget.h"
#include "GameLogic/GameSettings.h"
#include "InfiniteHorrorLog.h"
#include "Components/PanelWidget.h"
#include "Components/WidgetSwitcher.h"
#include "Groups/CommonButtonGroupBase.h"
#include "Input/UIActionBindingHandle.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

USettingsScreenWidget::USettingsScreenWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// The CommonUI back action (when configured) closes the screen.
	bIsBackHandler = true;
}

TOptional<FUIInputConfig> USettingsScreenWidget::GetDesiredInputConfig() const
{
	return TOptional<FUIInputConfig>();
}

void USettingsScreenWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (BackButton)
	{
		BackButton->OnClicked().AddUObject(this, &USettingsScreenWidget::CloseSettings);
	}

	BuildTabs();
}

void USettingsScreenWidget::BuildTabs()
{
	Sections.Reset();
	for (int32 ChildIndex = 0; ChildIndex < SectionSwitcher->GetChildrenCount(); ++ChildIndex)
	{
		if (USettingsSectionWidget* Section = Cast<USettingsSectionWidget>(SectionSwitcher->GetChildAt(ChildIndex)))
		{
			Section->SetOwningScreen(this);
			Sections.Add(Section);
		}
		else
		{
			UE_LOG(LogInfiniteHorror, Warning, TEXT("%s: SectionSwitcher child %d is not a USettingsSectionWidget and will not get a tab."), *GetName(), ChildIndex);
		}
	}

	TabContainer->ClearChildren();
	TabButtons.Reset();
	if (!TabButtonClass)
	{
		UE_LOG(LogInfiniteHorror, Warning, TEXT("%s: TabButtonClass is not set; the settings screen will have no tabs."), *GetName());
		return;
	}

	// The group keeps exactly one tab selected, so the selected style marks the open section.
	TabGroup = NewObject<UCommonButtonGroupBase>(this);
	TabGroup->SetSelectionRequired(true);

	for (const USettingsSectionWidget* Section : Sections)
	{
		UMenuButton* TabButton = CreateWidget<UMenuButton>(this, TabButtonClass);
		if (!TabButton)
		{
			continue;
		}
		TabButton->SetButtonText(Section->GetSectionTitle());
		TabButton->SetIsSelectable(true);
		TabButton->SetIsInteractableWhenSelected(false);
		TabContainer->AddChild(TabButton);
		TabGroup->AddWidget(TabButton);
		TabButtons.Add(TabButton);
	}

	TabGroup->NativeOnSelectedButtonBaseChanged.AddUObject(this, &USettingsScreenWidget::HandleTabSelected);
}

void USettingsScreenWidget::NativeOnActivated()
{
	// Before Super, so the focus target resolves against the section that is about to show.
	for (USettingsSectionWidget* Section : Sections)
	{
		Section->RefreshFromSettings();
	}

	if (TabGroup && TabButtons.Num() > 0)
	{
		TabGroup->SelectButtonAtIndex(0, false);
	}
	ShowSection(0);

	Super::NativeOnActivated();
}

void USettingsScreenWidget::NativeOnDeactivated()
{
	// Also covers the pause menu closing every screen at once.
	for (USettingsSectionWidget* Section : Sections)
	{
		// However the screen closed (including the pause key, which skips the prompt), unapplied edits go.
		Section->DiscardPendingChanges();
		Section->OnSettingsClosed();
	}
	if (UGameSettings* GameSettings = UGameSettings::Get())
	{
		GameSettings->SaveSettings();
	}

	Super::NativeOnDeactivated();
}

void USettingsScreenWidget::CloseSettings()
{
	const bool bHasPendingChanges = Sections.ContainsByPredicate([](const USettingsSectionWidget* Section) { return Section->HasPendingChanges(); });
	if (bHasPendingChanges && DiscardChangesDialogClass)
	{
		if (UConfirmationDialogWidget* Dialog = Cast<UConfirmationDialogWidget>(PushModal(DiscardChangesDialogClass)))
		{
			// Cancelling (or the back action on the dialog) keeps the player on this screen.
			Dialog->Setup(NSLOCTEXT("Settings", "DiscardPrompt", "You have changes that haven't been applied.\nDiscard them?"),
				NSLOCTEXT("Settings", "DiscardConfirm", "DISCARD"), NSLOCTEXT("Settings", "DiscardCancel", "CANCEL"),
				FOnConfirmationResult::CreateUObject(this, &USettingsScreenWidget::HandleDiscardResult));
			return;
		}
	}

	DeactivateWidget();
}

void USettingsScreenWidget::HandleDiscardResult(bool bDiscard)
{
	if (bDiscard && IsActivated())
	{
		DeactivateWidget();
	}
}

bool USettingsScreenWidget::NativeOnHandleBackAction()
{
	CloseSettings();
	return true;
}

void USettingsScreenWidget::SetModalStack(UCommonActivatableWidgetStack* InModalStack)
{
	ModalStack = InModalStack;
}

UCommonActivatableWidget* USettingsScreenWidget::PushModal(TSubclassOf<UCommonActivatableWidget> DialogClass)
{
	if (!DialogClass)
	{
		UE_LOG(LogInfiniteHorror, Warning, TEXT("%s: Cannot open a dialog whose class is not set."), *GetName());
		return nullptr;
	}

	UCommonActivatableWidgetStack* Stack = ModalStack.Get();
	if (!Stack)
	{
		UE_LOG(LogInfiniteHorror, Warning, TEXT("%s: Cannot open %s because this screen has no modal stack."), *GetName(), *DialogClass->GetName());
		return nullptr;
	}

	return Stack->AddWidget<UCommonActivatableWidget>(DialogClass);
}

void USettingsScreenWidget::HandleTabSelected(UCommonButtonBase* Button, int32 ButtonIndex)
{
	ShowSection(ButtonIndex);
}

void USettingsScreenWidget::ShowSection(int32 SectionIndex)
{
	if (!Sections.IsValidIndex(SectionIndex))
	{
		return;
	}

	SectionSwitcher->SetActiveWidget(Sections[SectionIndex]);
}

UWidget* USettingsScreenWidget::NativeGetDesiredFocusTarget() const
{
	const int32 SectionIndex = Sections.IndexOfByKey(Cast<USettingsSectionWidget>(SectionSwitcher->GetActiveWidget()));
	if (Sections.IsValidIndex(SectionIndex))
	{
		if (UWidget* SectionTarget = Sections[SectionIndex]->GetDesiredFocusTarget())
		{
			return SectionTarget;
		}
	}
	return TabButtons.Num() > 0 ? TabButtons[0].Get() : Super::NativeGetDesiredFocusTarget();
}
