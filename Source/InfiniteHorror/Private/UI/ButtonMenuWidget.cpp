// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.


#include "UI/ButtonMenuWidget.h"
#include "UI/MenuButton.h"
#include "UI/SettingsScreenWidget.h"
#include "Components/PanelWidget.h"
#include "Components/VerticalBoxSlot.h"
#include "Widgets/CommonActivatableWidgetContainer.h"
#include "InfiniteHorrorLog.h"

void UButtonMenuWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	RebuildButtons();
}

void UButtonMenuWidget::AddDefaultEntry(const FText& Label, FName Callback)
{
	FMenuEntry& Entry = Entries.AddDefaulted_GetRef();
	Entry.Label = Label;
	Entry.Callback = Callback;
}

void UButtonMenuWidget::RebuildButtons()
{
	if (!ButtonContainer)
	{
		return;
	}

	ButtonContainer->ClearChildren();
	GeneratedButtons.Reset();

	if (!ButtonClass)
	{
		if (!IsDesignTime())
		{
			UE_LOG(LogInfiniteHorror, Warning, TEXT("%s: ButtonClass is not set; the menu will have no buttons."), *GetName());
		}
		return;
	}

	for (int32 EntryIndex = 0; EntryIndex < Entries.Num(); ++EntryIndex)
	{
		UMenuButton* Button = CreateWidget<UMenuButton>(this, ButtonClass);
		if (!Button)
		{
			continue;
		}

		Button->SetButtonText(Entries[EntryIndex].Label);
		Button->OnClicked().AddUObject(this, &UButtonMenuWidget::HandleEntryClicked, EntryIndex);

		if (UVerticalBoxSlot* ButtonSlot = Cast<UVerticalBoxSlot>(ButtonContainer->AddChild(Button)))
		{
			ButtonSlot->SetPadding(ButtonPadding);
			ButtonSlot->SetHorizontalAlignment(HAlign_Fill);
		}
		GeneratedButtons.Add(Button);
	}
}

void UButtonMenuWidget::SetOwningStack(UCommonActivatableWidgetStack* InStack, UCommonActivatableWidgetStack* InModalStack)
{
	OwningStack = InStack;
	ModalStack = InModalStack;
}

UCommonActivatableWidget* UButtonMenuWidget::PushScreen(TSubclassOf<UCommonActivatableWidget> ScreenClass)
{
	if (!ScreenClass)
	{
		UE_LOG(LogInfiniteHorror, Warning, TEXT("%s: Cannot open a screen whose class is not set."), *GetName());
		return nullptr;
	}

	UCommonActivatableWidgetStack* Stack = OwningStack.Get();
	if (!Stack)
	{
		UE_LOG(LogInfiniteHorror, Warning, TEXT("%s: Cannot open %s because this menu was not pushed onto a stack (SetOwningStack was not called)."),
			*GetName(), *ScreenClass->GetName());
		return nullptr;
	}

	UCommonActivatableWidget* Screen = Stack->AddWidget<UCommonActivatableWidget>(ScreenClass);
	if (UButtonMenuWidget* ScreenMenu = Cast<UButtonMenuWidget>(Screen))
	{
		ScreenMenu->SetOwningStack(Stack, ModalStack.Get());
	}
	else if (USettingsScreenWidget* SettingsScreen = Cast<USettingsScreenWidget>(Screen))
	{
		SettingsScreen->SetModalStack(ModalStack.Get());
	}
	return Screen;
}

UCommonActivatableWidget* UButtonMenuWidget::PushModal(TSubclassOf<UCommonActivatableWidget> DialogClass)
{
	if (!DialogClass)
	{
		UE_LOG(LogInfiniteHorror, Warning, TEXT("%s: Cannot open a dialog whose class is not set."), *GetName());
		return nullptr;
	}

	UCommonActivatableWidgetStack* Stack = ModalStack.Get();
	if (!Stack)
	{
		UE_LOG(LogInfiniteHorror, Warning, TEXT("%s: Cannot open %s because this menu has no modal stack (pass one to SetOwningStack)."),
			*GetName(), *DialogClass->GetName());
		return nullptr;
	}

	return Stack->AddWidget<UCommonActivatableWidget>(DialogClass);
}

UMenuButton* UButtonMenuWidget::FindEntryButton(FName Callback) const
{
	// RebuildButtons skips entries whose button failed to create, so match by index only when the counts agree.
	if (GeneratedButtons.Num() != Entries.Num())
	{
		return nullptr;
	}

	const int32 EntryIndex = Entries.IndexOfByPredicate([Callback](const FMenuEntry& Entry) { return Entry.Callback == Callback; });
	return GeneratedButtons.IsValidIndex(EntryIndex) ? GeneratedButtons[EntryIndex].Get() : nullptr;
}

UWidget* UButtonMenuWidget::NativeGetDesiredFocusTarget() const
{
	return GeneratedButtons.Num() > 0 ? GeneratedButtons[0].Get() : Super::NativeGetDesiredFocusTarget();
}

void UButtonMenuWidget::HandleEntryClicked(int32 EntryIndex)
{
	if (!Entries.IsValidIndex(EntryIndex))
	{
		return;
	}

	const FName Callback = Entries[EntryIndex].Callback;
	UFunction* Function = FindFunction(Callback);
	if (!Function || Function->NumParms != 0)
	{
		UE_LOG(LogInfiniteHorror, Warning, TEXT("%s: menu entry %d callback '%s' is not a parameterless function on this widget."), *GetName(), EntryIndex, *Callback.ToString());
		return;
	}

	ProcessEvent(Function, nullptr);
}

TArray<FName> UButtonMenuWidget::GetCallbackOptions() const
{
	TArray<FName> Options;
	for (TFieldIterator<UFunction> It(GetClass(), EFieldIteratorFlags::IncludeSuper); It; ++It)
	{
		const UFunction* Function = *It;
		if (Function->NumParms != 0 || Function->HasAnyFunctionFlags(FUNC_Delegate))
		{
			continue;
		}

		// Only offer functions introduced by the menu or its Blueprints, not engine
		// functions or Blueprint overrides of engine events such as Construct.
		const UFunction* Original = Function;
		while (const UFunction* SuperFunction = Original->GetSuperFunction())
		{
			Original = SuperFunction;
		}
		if (Original->GetOwnerClass()->IsChildOf(UButtonMenuWidget::StaticClass()))
		{
			Options.AddUnique(Function->GetFName());
		}
	}
	Options.Sort(FNameLexicalLess());
	return Options;
}
