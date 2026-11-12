// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.


#include "UI/MenuStackHostWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

void UMenuStackHostWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// Runs before the Slate widget is built, so the stack becomes the root of the widget tree.
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		Stack = WidgetTree->ConstructWidget<UCommonActivatableWidgetStack>(UCommonActivatableWidgetStack::StaticClass(), TEXT("MenuStack"));
		// Menus appear and close instantly, as they did before they were hosted in a stack.
		Stack->SetTransitionDuration(0.0f);
		WidgetTree->RootWidget = Stack;
	}
}
