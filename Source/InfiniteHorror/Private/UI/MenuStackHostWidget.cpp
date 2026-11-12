// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.


#include "UI/MenuStackHostWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

void UMenuStackHostWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// Runs before the Slate widget is built, so the overlay becomes the root of the widget tree.
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
		WidgetTree->RootWidget = Root;

		// Later overlay children draw on top, so the modal stack sits above the menu stack. Being on a
		// higher layer also makes CommonUI route input to a dialog rather than the menu beneath it.
		const auto AddStack = [this, Root](const TCHAR* Name)
		{
			UCommonActivatableWidgetStack* NewStack = WidgetTree->ConstructWidget<UCommonActivatableWidgetStack>(UCommonActivatableWidgetStack::StaticClass(), Name);
			// Menus appear and close instantly, as they did before they were hosted in a stack.
			NewStack->SetTransitionDuration(0.0f);
			if (UOverlaySlot* StackSlot = Root->AddChildToOverlay(NewStack))
			{
				StackSlot->SetHorizontalAlignment(HAlign_Fill);
				StackSlot->SetVerticalAlignment(VAlign_Fill);
			}
			return NewStack;
		};

		Stack = AddStack(TEXT("MenuStack"));
		ModalStack = AddStack(TEXT("ModalStack"));
	}
}
