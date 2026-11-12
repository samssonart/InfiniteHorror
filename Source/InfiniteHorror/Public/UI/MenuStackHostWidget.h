// Copyright (c) 2024 - 2026 Samssonart. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "MenuStackHostWidget.generated.h"

class UCommonActivatableWidgetStack;

/**
 * @brief Full-screen widget holding two activatable widget stacks, built in C++ so it needs no UMG
 * asset. The menu stack hosts menus that can open further screens, such as pause -> settings; the
 * modal stack draws on top of it for dialogs that must keep the screen beneath them visible.
 */
UCLASS()
class INFINITEHORROR_API UMenuStackHostWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	/**
	 * @brief The stack that menus are pushed onto. Valid once the widget is initialized.
	 */
	UCommonActivatableWidgetStack* GetStack() const { return Stack; }

	/**
	 * @brief The stack that modal dialogs are pushed onto, drawn above GetStack(). Valid once the widget is initialized.
	 */
	UCommonActivatableWidgetStack* GetModalStack() const { return ModalStack; }

protected:
	virtual void NativeOnInitialized() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UCommonActivatableWidgetStack> Stack;

	UPROPERTY(Transient)
	TObjectPtr<UCommonActivatableWidgetStack> ModalStack;
};
